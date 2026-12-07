#include "../src/incident_desk.h"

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

void hashCollisions() {
    IncidentDesk desk;
    for (int id = 1; id <= 35; ++id) {
        const Incident& record = desk.add("Report " + std::to_string(id), "test-device",
                                          Severity::Low, "Fictional report");
        expect(record.id == id, "IDs should increase in reporting order");
    }

    // With 17 buckets, these IDs all hash to bucket 1.
    for (int id : {1, 18, 35}) {
        const Incident* record = desk.find(id);
        expect(record && record->id == id && record->title == "Report " + std::to_string(id),
               "Lookup should distinguish colliding records in the same bucket");
    }
    expect(desk.find(52) == nullptr, "An absent colliding ID should have no result");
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
    } catch (const std::exception& error) {
        std::cerr << "Core tests failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "7 core test groups passed.\n";
}
