#include "../src/algorithms.h"
#include "../src/device_index.h"
#include "../src/incident_desk.h"
#include "../src/network_map.h"
#include "../src/text_algorithms.h"

#include <initializer_list>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expectOrder(const IncidentDesk& desk, std::initializer_list<int> expected) {
    std::vector<int> actual;
    for (const Incident* incident : desk.activeRecords()) {
        expect(incident == desk.find(incident->id), "List should reference the hash-table record");
        expect(incident->status != Status::Resolved, "Resolved incident in active list");
        actual.push_back(incident->id);
    }
    expect(actual == std::vector<int>(expected), "Unexpected active list order or membership");
}

void priorityAndLookup() {
    IncidentDesk desk;
    desk.add("Suspicious email", "mailbox-test", Severity::Medium, "Employee reported a link");
    desk.add("Outdated software", "ws-22", Severity::Low, "Inventory flag");
    desk.add("Suspected ransomware", "ws-07", Severity::Critical, "Unexpected file changes");
    const Incident& logins = desk.add("Failed admin logins", "server-test", Severity::High,
                                     "Five fictional failures");
    desk.add("Unusual admin session", "ws-15", Severity::High, "Review requested");

    expectOrder(desk, {3, 4, 5, 1, 2});
    const Incident* found = desk.find(4);
    expect(found == &logins && found->title == "Failed admin logins" &&
               found->device == "server-test" && found->severity == Severity::High &&
               found->status == Status::Open && found->description == "Five fictional failures",
           "Lookup should return the original record with all its fields");
    expect(desk.find(999) == nullptr && desk.find(0) == nullptr && desk.find(-1) == nullptr,
           "Missing and nonpositive IDs should have no result");
}

Incident fictionalRecord(int id) {
    return {id, "Report " + std::to_string(id), "test-device", Severity::Low, Status::Open, "Fictional report"};
}

void hashCollisions() {
    // With the starting 17 buckets, these IDs all hash to bucket 1.
    IncidentTable table;
    for (int id : {1, 18, 35}) {
        table.insert(fictionalRecord(id));
    }
    expect(table.bucketCount() == IncidentTable::initialBuckets, "Three records should not resize the table");
    for (int id : {1, 18, 35}) {
        const Incident* record = table.find(id);
        expect(record && record->id == id && record->title == "Report " + std::to_string(id),
               "Lookup should distinguish colliding records in the same bucket");
    }
    expect(table.find(52) == nullptr, "An absent colliding ID should have no result");

    IncidentDesk desk;
    for (int id = 1; id <= 35; ++id) {
        expect(desk.add("Report " + std::to_string(id), "test-device", Severity::Low, "Fictional report").id == id,
               "IDs should increase in reporting order");
    }
    for (int id = 1; id <= 35; ++id) {
        expect(desk.find(id) && desk.find(id)->id == id, "Every record should be found after resizing");
    }
}

void hashTableResizing() {
    IncidentTable table;
    const Incident& first = table.insert(fictionalRecord(1));
    std::size_t resizes = 0;
    std::size_t buckets = table.bucketCount();
    for (int id = 2; id <= 200; ++id) {
        table.insert(fictionalRecord(id));
        expect(table.loadFactor() <= 0.75, "Insert should keep the load factor at or below 0.75");
        if (table.bucketCount() != buckets) {
            expect(table.bucketCount() == 2 * buckets + 1, "Each resize should use 2b + 1 buckets");
            buckets = table.bucketCount();
            ++resizes;
        }
    }
    // 17 -> 35 -> 71 -> 143 -> 287 buckets for 200 records.
    expect(resizes == 4 && table.bucketCount() == 287 && table.size() == 200,
           "200 records should trigger four resizes");
    expect(table.find(1) == &first, "Rehashing should relink nodes without moving the records");
    for (int id = 1; id <= 200; ++id) {
        expect(table.find(id) && table.find(id)->id == id, "Every record should be found after rehashing");
    }
    expect(table.records().size() == 200, "Rehashing should neither lose nor duplicate records");

    // Pointers held by the active list must survive a resize triggered by the desk.
    IncidentDesk desk;
    for (int id = 1; id <= 40; ++id) {
        desk.add("Report " + std::to_string(id), "ws-01", id % 2 ? Severity::High : Severity::Low, "Review");
    }
    std::vector<int> expected;
    for (int id = 1; id <= 40; id += 2) expected.push_back(id);
    for (int id = 2; id <= 40; id += 2) expected.push_back(id);
    std::vector<int> actual;
    for (const Incident* incident : desk.activeRecords()) {
        expect(incident == desk.find(incident->id), "List should still reference the table record");
        actual.push_back(incident->id);
    }
    expect(actual == expected, "Active order should survive resizing");
    const auto counts = desk.summary();
    expect(counts.hashBuckets == 71 && counts.loadFactor > 0.56 && counts.loadFactor < 0.57,
           "The summary should report 40 records in 71 buckets");
}

void statusChangesAndUndo() {
    IncidentDesk desk;
    const Incident& olderHigh = desk.add("Older report", "ws-01", Severity::High, "Review");
    const Incident& newerHigh = desk.add("Newer report", "ws-02", Severity::High, "Review");
    desk.add("Low report", "ws-03", Severity::Low, "Review");
    desk.add("Critical report", "ws-04", Severity::Critical, "Review");

    expect(desk.changeStatus(1, Status::InProgress) == StatusChange::Changed,
           "Open should change to In Progress");
    expectOrder(desk, {4, 1, 2, 3});
    expect(desk.changeStatus(1, Status::Resolved) == StatusChange::Changed,
           "In Progress should change to Resolved");
    expectOrder(desk, {4, 2, 3});
    expect(desk.find(1) == &olderHigh && olderHigh.status == Status::Resolved,
           "Resolved report should still be searchable");
    expect(desk.changeStatus(2, Status::Resolved) == StatusChange::Changed,
           "Open should change directly to Resolved");
    expectOrder(desk, {4, 3});

    expect(desk.undo() == &newerHigh && newerHigh.status == Status::Open,
           "Undo should first restore the most recent resolution");
    expectOrder(desk, {4, 2, 3});
    expect(desk.undo() == &olderHigh && olderHigh.status == Status::InProgress,
           "Undo should restore the previous In Progress status");
    expectOrder(desk, {4, 1, 2, 3});
    expect(desk.undo() == &olderHigh && olderHigh.status == Status::Open,
           "Undo should then restore the first change");
    expectOrder(desk, {4, 1, 2, 3});
    expect(desk.undo() == nullptr, "Undo should leave no new entries");
}

void reopeningAndEmptyList() {
    IncidentDesk desk;
    const Incident& record = desk.add("Example report", "ws-01", Severity::High, "Review");
    expect(desk.changeStatus(record.id, Status::Resolved) == StatusChange::Changed,
           "Resolution should succeed");
    expectOrder(desk, {});

    expect(desk.changeStatus(record.id, Status::InProgress) == StatusChange::Changed,
           "Reopening should succeed");
    expectOrder(desk, {1});
    expect(desk.undo() == &record && record.status == Status::Resolved,
           "Undoing a reopening should restore Resolved");
    expectOrder(desk, {});
    expect(desk.add("Second report", "ws-02", Severity::High, "Review").id == 2,
           "Resolving an incident must not recycle its ID");
    expect(desk.undo() == &record && record.status == Status::Open,
           "Undoing the original resolution should restore Open");
    expectOrder(desk, {1, 2});
}

void rejectedChangesAndEmptyHistory() {
    IncidentDesk desk;
    expectOrder(desk, {});
    expect(desk.find(1) == nullptr && desk.undo() == nullptr, "Fresh desk should be empty");
    const Incident& record = desk.add("Example report", "ws-01", Severity::High, "Review");
    expect(desk.undo() == nullptr, "Adding a report should not create a status history entry");
    expect(desk.changeStatus(record.id, Status::InProgress) == StatusChange::Changed,
           "A valid change should be recorded");
    expect(desk.changeStatus(record.id, Status::InProgress) == StatusChange::Unchanged,
           "Repeating a status should report no change");
    expect(desk.changeStatus(record.id, static_cast<Status>(99)) == StatusChange::Invalid,
           "Invalid status should be rejected");
    expect(desk.changeStatus(999, Status::Resolved) == StatusChange::NotFound,
           "Updating a missing ID should fail");
    expect(record.status == Status::InProgress, "Rejected changes should preserve status");
    expect(desk.undo() == &record && record.status == Status::Open,
           "Undo should skip all rejected changes");
    expect(desk.undo() == nullptr, "Rejected changes should leave no undo entries");
    expectOrder(desk, {1});
}

void expectIds(const std::vector<const Incident*>& records, std::initializer_list<int> expected) {
    std::vector<int> ids;
    for (const Incident* record : records) {
        ids.push_back(record->id);
    }
    expect(ids == std::vector<int>(expected), "Unexpected matching incident IDs or order");
}

void filtersAndSummary() {
    IncidentDesk desk;
    expectIds(desk.filterRecords(), {});
    const auto empty = desk.summary();
    expect(empty.total() == 0 && empty.active() == 0 &&
               empty.bySeverity == std::array<std::size_t, 4>{0, 0, 0, 0},
           "An empty desk should show zero counts");

    desk.add("Logins", "ws-01", Severity::High, "Review");
    const Incident& newer = desk.add("Session", "ws-02", Severity::High, "Review");
    desk.add("Update", "ws-03", Severity::Low, "Review");
    expect(desk.changeStatus(1, Status::InProgress) == StatusChange::Changed, "Change status of #1");
    expect(desk.changeStatus(2, Status::Resolved) == StatusChange::Changed, "Resolve #2");
    expectIds(desk.filterRecords(), {1, 2, 3});
    expectIds(desk.filterRecords(Severity::High), {1, 2});
    expectIds(desk.filterRecords(std::nullopt, Status::Resolved), {2});
    expectIds(desk.filterRecords(Severity::High, Status::InProgress), {1});
    expectIds(desk.filterRecords(Severity::Low, Status::Resolved), {});
    const auto resolved = desk.summary();
    expect(resolved.total() == 3 && resolved.open == 1 && resolved.inProgress == 1 &&
               resolved.resolved == 1 && resolved.active() == 2 &&
               resolved.bySeverity == std::array<std::size_t, 4>{0, 2, 0, 1},
           "The summary should include resolved cases in severity totals");
    expectOrder(desk, {1, 3});
    expect(desk.undo() == &newer, "Read-only operations should leave undo history unchanged");
    expectOrder(desk, {1, 2, 3});
    const auto restored = desk.summary();
    expect(restored.total() == 3 && restored.active() == 3 && restored.open == 2 &&
               restored.inProgress == 1 && restored.resolved == 0 && restored.bySeverity == resolved.bySeverity,
           "Undo should update status and active counts while retaining severity totals");
}

void restoredRecordOrderAndIds() {
    IncidentDesk desk({
        {90, "Resolved report", "ws-90", Severity::High, Status::Resolved, "Review complete"},
        {42, "Newer High", "ws-42", Severity::High, Status::InProgress, "Review started"},
        {7, "Older High", "ws-07", Severity::High, Status::Open, "Review"},
        {4, "Critical report", "ws-04", Severity::Critical, Status::Open, "Review"},
    });
    expectOrder(desk, {4, 7, 42});
    expectIds(desk.filterRecords(std::nullopt, Status::Resolved), {90});
    expect(desk.undo() == nullptr, "Imported reports should start with an empty undo history");
    expect(desk.add("Later report", "ws-91", Severity::High, "Review").id == 91,
           "The next ID should follow the highest loaded ID, including resolved reports");
    expectOrder(desk, {4, 7, 42, 91});
}

void mergeSortAndBinarySearch() {
    std::vector<int> empty;
    mergeSort(empty, [](int a, int b) { return a < b; });
    expect(empty.empty() && binarySearch(empty, 5) == -1, "Empty input should stay empty");

    std::vector<int> numbers{38, 27, 43, 3, 9, 82, 10, 3};
    mergeSort(numbers, [](int a, int b) { return a < b; });
    expect(numbers == std::vector<int>{3, 3, 9, 10, 27, 38, 43, 82}, "Merge sort should sort ascending");
    expect(binarySearch(numbers, 43) == 6 && binarySearch(numbers, 82) == 7 && binarySearch(numbers, 9) == 2,
           "Binary search should find present values");
    expect(binarySearch(numbers, 1) == -1 && binarySearch(numbers, 50) == -1 && binarySearch(numbers, 100) == -1,
           "Binary search should report missing values");

    // Stability: equal keys keep their original order.
    std::vector<std::pair<int, char>> pairs{{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}, {2, 'e'}};
    mergeSort(pairs, [](const auto& a, const auto& b) { return a.first < b.first; });
    expect(pairs == std::vector<std::pair<int, char>>{{1, 'b'}, {1, 'd'}, {2, 'a'}, {2, 'c'}, {2, 'e'}},
           "Merge sort should be stable");

    std::vector<int> reversed;
    for (int value = 1000; value >= 1; --value) reversed.push_back(value);
    mergeSort(reversed, [](int a, int b) { return a < b; });
    for (int value = 1; value <= 1000; ++value) {
        expect(reversed[value - 1] == value && binarySearch(reversed, value) == value - 1,
               "Sorting reversed input should give 1..1000");
    }
}

std::string deviceName(int number) {
    return std::string("dev-") + (number < 10 ? "0" : "") + std::to_string(number);
}

void deviceIndexBalance() {
    // Sorted input would make an ordinary BST a straight line of height 31. AVL keeps it at 5.
    DeviceIndex index;
    for (int number = 1; number <= 31; ++number) {
        index.add(deviceName(number), number);
        expect(index.valid(), "The tree should stay a valid, balanced BST after every insert");
    }
    expect(index.deviceCount() == 31 && index.height() == 5, "31 sorted inserts should give height 5");

    // Sorted input above uses RR rotations. Reverse input uses LL. 30, 10, 20 needs LR, and
    // 10, 30, 20 needs RL. Each three-node case must end as a balanced tree of height 2.
    DeviceIndex reverse;
    for (int number = 31; number >= 1; --number) reverse.add(deviceName(number), number);
    expect(reverse.valid() && reverse.height() == 5, "Reverse inserts should also give height 5");
    for (const auto& order : {std::vector<int>{30, 10, 20}, std::vector<int>{10, 30, 20}}) {
        DeviceIndex small;
        for (int number : order) small.add(deviceName(number), number);
        expect(small.valid() && small.height() == 2, "LR and RL cases should rebalance to height 2");
    }
    DeviceIndex zigzag;
    for (int number : {30, 10, 20, 5, 8, 25, 27, 1, 3, 15, 12}) zigzag.add(deviceName(number), number);
    expect(zigzag.valid() && zigzag.height() <= 4, "Mixed insertion orders should stay balanced");

    index.add("dev-07", 40);
    const std::vector<int>* ids = index.find("dev-07");
    expect(ids && *ids == std::vector<int>{7, 40} && index.deviceCount() == 31,
           "A repeated device should add an ID without adding a node");
    expect(index.find("dev-99") == nullptr && index.find("") == nullptr, "Missing devices should not be found");

    const auto entries = index.inOrder();
    expect(entries.size() == 31, "Inorder traversal should visit every device");
    for (std::size_t position = 0; position < entries.size(); ++position) {
        expect(entries[position].device == deviceName(static_cast<int>(position) + 1),
               "Inorder traversal should list devices in sorted order");
    }

    IncidentDesk desk({
        {3, "Third", "ws-07", Severity::Low, Status::Open, "Review"},
        {1, "First", "ws-07", Severity::High, Status::Resolved, "Review"},
        {2, "Second", "mail-gw", Severity::High, Status::Open, "Review"},
    });
    desk.add("Fourth", "ws-07", Severity::Critical, "Review");
    std::vector<int> onDevice;
    for (const Incident* incident : desk.incidentsOnDevice("ws-07")) {
        expect(incident == desk.find(incident->id), "Device results should be the table records");
        onDevice.push_back(incident->id);
    }
    expect(onDevice == std::vector<int>{1, 3, 4}, "Device lookup should include all its incidents by ID");
    expect(desk.incidentsOnDevice("unknown").empty(), "An unknown device should have no incidents");
    const auto devices = desk.devicesInOrder();
    expect(devices.size() == 2 && devices[0].device == "mail-gw" && devices[1].device == "ws-07",
           "The desk should list devices A-Z");
}

void queueAndHeap() {
    VertexQueue queue;
    expect(queue.empty(), "A new queue should be empty");
    queue.push(1);
    queue.push(2);
    expect(queue.pop() == 1, "The queue should be first in, first out");
    queue.push(3);
    expect(queue.pop() == 2 && queue.pop() == 3 && queue.empty(), "The queue should empty in order");
    queue.push(4);
    expect(queue.pop() == 4 && queue.empty(), "The queue should be reusable after emptying");

    MinHeap heap;
    for (int distance : {9, 4, 7, 1, 8, 2, 6, 3, 5, 4}) {
        heap.push({distance, distance * 10});
    }
    std::vector<int> popped;
    while (!heap.empty()) popped.push_back(heap.pop().priority);
    expect(popped == std::vector<int>{1, 2, 3, 4, 4, 5, 6, 7, 8, 9}, "The heap should pop the smallest first");
    heap.push({5, 2});
    heap.push({5, 1});
    expect(heap.pop().id == 1 && heap.pop().id == 2, "Equal priorities should pop by id");
}

NetworkMap sampleNetwork() {
    return NetworkMap({
        {"ws-07", "core-switch", 1}, {"ws-15", "core-switch", 1}, {"core-switch", "server-test", 3},
        {"server-test", "dc-01", 2}, {"core-switch", "dc-01", 8}, {"island-a", "island-b", 1},
    });
}

void networkSearches() {
    const NetworkMap network = sampleNetwork();
    expect(network.deviceCount() == 7 && network.linkCount() == 6, "Seven devices and six links");
    expect(network.contains("dc-01") && !network.contains("dc-02"), "Binary search should find map devices");

    std::vector<std::string> names;
    std::vector<int> hops;
    for (const DeviceReach& reach : network.withinHops("ws-07", 2)) {
        names.push_back(reach.device);
        hops.push_back(reach.hops);
    }
    expect(names == std::vector<std::string>{"ws-07", "core-switch", "ws-15", "server-test", "dc-01"} &&
               hops == std::vector<int>{0, 1, 2, 2, 2},
           "BFS should visit devices in order of hop count");
    expect(network.withinHops("ws-07", 1).size() == 2 && network.withinHops("nowhere", 3).empty(),
           "BFS should respect the hop limit and an unknown start");

    // The direct link has fewer hops (2) but costs 9. Dijkstra picks the cheaper 3-link path.
    const auto path = network.cheapestPath("ws-07", "dc-01");
    expect(path && path->cost == 6 &&
               path->devices == std::vector<std::string>{"ws-07", "core-switch", "server-test", "dc-01"},
           "Dijkstra should choose the lowest total cost");
    const auto self = network.cheapestPath("dc-01", "dc-01");
    expect(self && self->cost == 0 && self->devices == std::vector<std::string>{"dc-01"},
           "A path to the same device should cost 0");
    expect(!network.cheapestPath("ws-07", "island-a") && !network.cheapestPath("ws-07", "missing"),
           "Unreachable or unknown targets should have no path");

    for (const NetworkLink& bad : {NetworkLink{"a", "a", 1}, NetworkLink{"a", "b", 0},
                                   NetworkLink{"a", "b", 1001}, NetworkLink{" ", "b", 1}}) {
        bool rejected = false;
        try {
            NetworkMap invalid({bad});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        expect(rejected, "Invalid links should be rejected");
    }
    expect(NetworkMap().empty() && NetworkMap().withinHops("a", 1).empty(), "An empty map has no devices");
}

void blastRadiusUsesDeskRecords() {
    IncidentDesk desk;
    desk.add("Ransomware", "ws-07", Severity::Critical, "Review");
    desk.add("Session", "ws-15", Severity::High, "Review");
    desk.add("Old alert", "ws-15", Severity::Low, "Review");
    desk.add("Logins", "server-test", Severity::High, "Review");
    expect(desk.changeStatus(3, Status::Resolved) == StatusChange::Changed, "Resolve #3");

    const auto exposed = blastRadius(desk, sampleNetwork(), "ws-07", 2);
    expect(exposed.size() == 5, "Blast radius should cover the BFS result");
    auto ids = [](const ExposedDevice& device) {
        std::vector<int> result;
        for (const Incident* incident : device.activeIncidents) result.push_back(incident->id);
        return result;
    };
    expect(exposed[0].device == "ws-07" && ids(exposed[0]) == std::vector<int>{1}, "Start device and its case");
    expect(exposed[1].device == "core-switch" && ids(exposed[1]).empty(), "No cases on the switch");
    expect(exposed[2].device == "ws-15" && ids(exposed[2]) == std::vector<int>{2},
           "Resolved incidents should be left out");
    expect(exposed[3].device == "server-test" && ids(exposed[3]) == std::vector<int>{4}, "Server case");
}

void longestCommonSubsequenceAndDuplicates() {
    // Study guide example: X = ABCD, Y = ACBD has an LCS of length 3 (ABD or ACD).
    expect(longestCommonSubsequence("ABCD", "ACBD") == 3, "LCS of ABCD and ACBD should be 3");
    expect(longestCommonSubsequence("", "abc") == 0 && longestCommonSubsequence("abc", "abc") == 3 &&
               longestCommonSubsequence("abc", "xyz") == 0,
           "LCS edge cases");
    expect(titleSimilarity("Failed Admin Logins", "failed admin logins") == 1.0, "Similarity should ignore case");
    expect(titleSimilarity("abc", "xyz") == 0.0, "Unrelated text should score 0");

    IncidentDesk desk;
    desk.add("Failed admin logins", "server-test", Severity::High, "Review");
    desk.add("Suspected ransomware", "ws-07", Severity::Critical, "Review");
    desk.add("Failed admin login burst", "server-test", Severity::Low, "Review");
    desk.add("Suspicious email", "mailbox-test", Severity::Medium, "Review");

    const auto matches = similarActiveIncidents(desk, "Failed admin login attempts");
    expect(matches.size() == 2 && matches[0].incident->id == 1 && matches[1].incident->id == 3 &&
               matches[0].similarity > matches[1].similarity && matches[1].similarity >= 0.75,
           "Near-duplicate titles should be found, most similar first");
    expect(similarActiveIncidents(desk, "Phishing email").empty(), "Unrelated titles should not match");
    expect(desk.changeStatus(1, Status::Resolved) == StatusChange::Changed, "Resolve #1");
    const auto afterResolve = similarActiveIncidents(desk, "Failed admin login attempts");
    expect(afterResolve.size() == 1 && afterResolve[0].incident->id == 3, "Resolved incidents should be skipped");
}

void huffmanCoding() {
    // Study guide example: frequencies A5 B9 C12 D13 E16 F45 give these exact codes.
    std::string text = std::string(5, 'A') + std::string(9, 'B') + std::string(12, 'C') +
                       std::string(13, 'D') + std::string(16, 'E') + std::string(45, 'F');
    const HuffmanCode code(text);
    std::vector<std::string> codes;
    for (char symbol : std::string("FEDCBA")) {
        for (const auto& entry : code.symbols()) {
            if (entry.symbol == symbol) codes.push_back(entry.code);
        }
    }
    expect(codes == std::vector<std::string>{"0", "111", "101", "100", "1101", "1100"},
           "Huffman codes should match the study guide tree");
    expect(code.symbols().front().symbol == 'F' && code.symbols().back().symbol == 'A',
           "Symbols should be listed most frequent first");
    const std::string bits = code.encode(text);
    expect(bits.size() == 224 && code.decode(bits) == text, "Encoding should take 224 bits and decode exactly");
    expect(code.encode("FACE") == "01100100111" && code.decode("01100100111") == "FACE",
           "Encoding and decoding a short word");

    const HuffmanCode single("zzzz");
    expect(single.encode("zz") == "00" && single.decode("000") == "zzz", "One symbol still gets a 1-bit code");
    const HuffmanCode empty("");
    expect(empty.symbolCount() == 0 && empty.decode("") == "", "Empty text has no codes");
    bool rejected = false;
    try {
        code.encode("Z");
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    expect(rejected, "Characters outside the original text cannot be encoded");

    IncidentDesk desk;
    expect(archiveReport(desk).characters == 0 && archiveReport(desk).roundTrip, "An empty archive");
    desk.add("Suspicious email", "mailbox-test", Severity::Medium, "Employee reported a link");
    desk.add("Outdated software", "ws-22", Severity::Low, "Inventory flag");
    const ArchiveReport report = archiveReport(desk);
    expect(report.roundTrip && report.characters > 0 && report.fixedBits == 8 * report.characters &&
               report.huffmanBits < report.fixedBits && report.commonSymbols.size() == 5,
           "The archive should compress and decode exactly");
}

}  // namespace

int main() {
    try {
        priorityAndLookup();
        hashCollisions();
        statusChangesAndUndo();
        reopeningAndEmptyList();
        rejectedChangesAndEmptyHistory();
        filtersAndSummary();
        restoredRecordOrderAndIds();
        hashTableResizing();
        mergeSortAndBinarySearch();
        deviceIndexBalance();
        queueAndHeap();
        networkSearches();
        blastRadiusUsesDeskRecords();
        longestCommonSubsequenceAndDuplicates();
        huffmanCoding();
    } catch (const std::exception& error) {
        std::cerr << "Core tests failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "15 core test groups passed.\n";
}
