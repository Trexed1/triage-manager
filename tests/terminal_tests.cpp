// Runs the real terminal program in temporary folders and checks what it prints and saves.
// Usage, from the project root: ./build/terminal_tests ./build/cyber_incident_desk

#include "test_support.h"

#include <sys/stat.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace testkit;

namespace {

fs::path program;   // Absolute path of the program under test
fs::path examples;  // The project's examples folder

RunResult launch(const fs::path& folder, const std::string& input, bool limitFileSize = false) {
    return runProgram({program.string()}, folder, input, limitFileSize);
}

// Runs a session that must end normally: exit code 0, no errors, and the goodbye line.
std::string runTerminal(const fs::path& folder, const std::string& input) {
    const RunResult result = launch(folder, input);
    expect(result.exitCode == 0, "Exit code " + std::to_string(result.exitCode) + "\n" + result.err);
    expect(result.err.empty(), result.err);
    expect(endsWith(result.out, "Goodbye.\n"), result.out);
    return result.out;
}

std::vector<std::string> rows(const std::string& output) {
    std::vector<std::string> found;
    std::istringstream lines(output);
    for (std::string line; std::getline(lines, line);) {
        if (startsWith(line, "#")) {
            found.push_back(line);
        }
    }
    return found;
}

// IDs from every listing row, such as "#3 | Suspected ransomware | Critical | Open".
std::vector<int> listingIds(const std::string& output) {
    std::vector<int> ids;
    for (const std::string& row : rows(output)) {
        ids.push_back(std::stoi(row.substr(1)));
    }
    return ids;
}

bool hasTemporarySaves(const fs::path& folder) {
    for (const auto& entry : fs::directory_iterator(folder)) {
        if (startsWith(entry.path().filename().string(), "incidents.txt.tmp.")) {
            return true;
        }
    }
    return false;
}

ino_t inodeOf(const fs::path& path) {
    struct stat info {};
    expect(stat(path.c_str(), &info) == 0, "Could not stat " + path.string());
    return info.st_ino;
}

void checkDemo(const fs::path& folder) {
    const std::string output = runTerminal(folder, readFile(examples / "checkpoint-input.txt"));
    const std::vector<std::string> listed = rows(output);
    expect(listingIds(output) == std::vector<int>{3, 4, 5, 1, 2, 3, 5, 1, 2, 3, 4, 5, 1, 2}, output);
    auto listedRow = [&](const std::string& row) {
        for (const std::string& line : listed) {
            if (line == row) return true;
        }
        return false;
    };
    expect(listedRow("#4 | Failed admin logins | High | Open"), output);
    expect(contains(output, "Title: Failed admin logins\nAffected device or IP: server-test"), output);
    expect(contains(output, "Incident #4 marked Resolved.") && contains(output, "Status: Resolved"), output);
    expect(contains(output, "Restored incident #4 to In Progress."), output);
    expect(listedRow("#4 | Failed admin logins | High | In Progress"), output);
}

void checkInvalidInput(const fs::path& folder) {
    const std::vector<std::string> lines = {
        "2", "5",                                     // Empty active list and history
        "hello", "14", "1.0",                         // Invalid menu choices
        "3", "1abc", "3", "2147483648", "3", "0",     // Invalid IDs
        "3", "42",                                    // Missing ID
        "1", " ",                                     // Blank title
        "1", "Report with spaces", "\t",              // Blank device
        "1", "Report with spaces", "ws-01", "5",      // Invalid severity
        "1", "Report with spaces", "ws-01", "2", " ", // Blank evidence note
        "1", "Report with spaces", "ws-01", "2", "Evidence with spaces",
        "4", "1", "2",                                // Valid status change
        "4", "1", "7",                                // Invalid status
        "4", "1", "2",                                // Unchanged status
        "4", "42", "3",                               // Missing ID
        "7", "5", "7", "0", "4",                      // Invalid filter criteria
        "5", "5", "2", "6", "",                       // Undo once, then exit
    };
    const std::string output = runTerminal(folder, join(lines));
    expect(countOf(output, "Invalid input.") == 10, output);
    expect(countOf(output, "This field is required.") == 3, output);
    expect(countOf(output, "Incident #42 was not found.") == 2, output);
    expect(countOf(output, "Added incident #1.") == 1 && !contains(output, "Added incident #2."), output);
    expect(contains(output, "No active incidents."), output);
    expect(countOf(output, "No status changes to undo.") == 2, output);
    expect(contains(output, "Incident #1 is already In Progress."), output);
    expect(countOf(output, "Restored incident #1 to Open.") == 1, output);
    expect(contains(output, "#1 | Report with spaces | High | Open"), output);
}

void checkEndOfInput(const fs::path& folder) {
    const fs::path data = folder / "incidents.txt";
    runTerminal(folder, "");
    std::string output = runTerminal(folder, "1\nPartial report\n");
    expect(!contains(output, "Added incident"), output);
    expect(!fs::exists(data), "EOF before a valid add should leave a missing file alone");
    runTerminal(folder, "9\n6\n");
    expect(readFile(data) == "CYBER_INCIDENT_DESK 1\n0\n", readFile(data));
    expect(contains(runTerminal(folder, "2\n6\n"), "No active incidents."), "Empty save should load");
    output = runTerminal(folder, "1\nReport\nws-01\n2\nEvidence\n4\n1\n");
    expect(contains(output, "Added incident #1.") && !contains(output, "marked"), output);
    expect(contains(output, "Saved incidents to incidents.txt."), output);
    const std::string restored = runTerminal(folder, "2\n5\n6\n");
    expect(contains(restored, "#1 | Report | High | Open"), restored);
    expect(contains(restored, "No status changes to undo."), restored);
}

void checkSaveAndRestart(const fs::path& folder) {
    const std::string title = R"(Reported "login" | alert \ east)";
    const std::string device = R"(asset "lab" | ws-01 \ desk)";
    const std::string note = R"(Look at "sign-in" | ticket \ notes)";
    std::string setup = "1\n" + title + "\n" + device + "\n2\n" + note + "\n";
    setup += "1\nSecond High\nws-02\n2\nReview started\n1\nThird High\nws-03\n2\nReview complete\n";
    const std::string output = runTerminal(folder, setup + "4\n1\n2\n9\n5\n4\n2\n2\n4\n3\n3\n6\n");
    expect(countOf(output, "Saved incidents to incidents.txt.") == 2, output);
    expect(contains(output, "Restored incident #1 to Open."), "Saving cleared the current undo history");
    const fs::path data = folder / "incidents.txt";
    const std::string original = readFile(data);
    expect(startsWith(original, "CYBER_INCIDENT_DESK 1\n3\n"), original);

    const ino_t before = inodeOf(data);
    const std::string readOnly = runTerminal(folder, "2\n3\n1\n3\n3\n5\n7\n2\n3\n8\n6\n");
    expect(listingIds(readOnly) == std::vector<int>{1, 2, 3}, readOnly);
    expect(contains(readOnly, "Incident #1\nTitle: " + title + "\nAffected device or IP: " + device +
                                  "\nSeverity: High\nStatus: Open\nDescription: " + note + "\n"),
           readOnly);
    expect(contains(readOnly, "#2 | Second High | High | In Progress"), readOnly);
    expect(contains(readOnly, "Incident #3\nTitle: Third High\nAffected device or IP: ws-03\nSeverity: High\n"
                              "Status: Resolved\nDescription: Review complete\n"),
           readOnly);
    expect(contains(readOnly, "No status changes to undo."), readOnly);
    expect(contains(readOnly, "Total incidents: 3\nOpen: 1\nIn Progress: 1\nResolved: 1\nActive: 2"), readOnly);
    expect(readFile(data) == original && inodeOf(data) == before, "A session without changes must not save");

    const std::string newReport = runTerminal(folder, "1\nAfter restart\nws-04\n4\nNew case\n6\n");
    expect(contains(newReport, "Added incident #4."), newReport);
    expect(countOf(runTerminal(folder, "2\n6\n"), "#4 | After restart | Low | Open") == 1, "New ID after restart");
}

void checkFiltersAndSummary(const fs::path& folder) {
    const std::vector<std::string> lines = {
        "8", "7", "0", "0",                             // Empty counts and empty filter
        "1", "First High", "ws-01", "2", "Review",
        "1", "Low report", "ws-02", "4", "Update",
        "1", "Second High", "ws-03", "2", "Review",
        "4", "3", "3", "4", "1", "2",                   // Resolve #3, then start #1
        "7", "2", "0", "7", "0", "3", "7", "2", "3",    // Severity, status, and combined
        "7", "4", "3", "7", "0", "0",                   // No match and All/All
        "8", "5", "8", "2", "6", "",                    // Counts before and after undo
    };
    const std::string output = runTerminal(folder, join(lines));
    expect(listingIds(output) == std::vector<int>{1, 3, 3, 3, 1, 2, 3, 1, 2}, output);
    expect(countOf(output, "No incidents match those filters.") == 2, output);
    expect(contains(output, "Total incidents: 0\nOpen: 0\nIn Progress: 0\nResolved: 0\nActive: 0"), output);
    expect(contains(output, "Total incidents: 3\nOpen: 1\nIn Progress: 1\nResolved: 1\nActive: 2"), output);
    expect(contains(output, "Restored incident #1 to Open."), output);
    expect(contains(output, "Total incidents: 3\nOpen: 2\nIn Progress: 0\nResolved: 1\nActive: 2"), output);
    expect(contains(output, "Critical: 0\nHigh: 2\nMedium: 0\nLow: 1"), output);
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    text.replace(text.find(from), from.size(), to);
    return text;
}

void checkRejectedFiles(const fs::path& folder) {
    const fs::path data = folder / "incidents.txt";
    const std::string header = "CYBER_INCIDENT_DESK 1\n";
    const std::string record = "1 2 1 \"Report\" \"ws-01\" \"Review\"\n";
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"CYBER_INCIDENT_DESK 2\n0\n", "unsupported save format"},
        {header + "-1\n", "incident count"},
        {header + "2\n" + record + record, "Duplicate or invalid incident ID"},
        {header + "1\n" + replaced(record, "1 2 1", "0 2 1"), "Duplicate or invalid incident ID"},
        {header + "1\n" + replaced(record, "1 2 1", "1 9 1"), "Invalid severity or status"},
        {header + "1\n" + replaced(record, "1 2 1", "1 2 9"), "Invalid severity or status"},
        {header + "1\n" + replaced(record, "\"Review\"", "\"  \""), "Missing or invalid text"},
        {header + "1\n" + replaced(record, "\"Report\"", "Report"), "Malformed incident record"},
        {header + "1\n" + replaced(record, "\"Report\" ", "\"Report\""), "Malformed incident record"},
        {header + "1\n" + record.substr(0, record.size() - 2), "Malformed incident record"},
        {header + "2\n" + record, "Incomplete save file"},
        {header + "0\n" + record, "Unexpected data"},
    };
    for (const auto& [text, message] : cases) {
        writeFile(data, text);
        const RunResult result = launch(folder, "6\n");
        expect(result.exitCode == 1 && contains(result.err, message), message + " expected, got: " + result.err);
        expect(!contains(result.out, "Add incident"), "The menu must not open for a bad file");
        expect(readFile(data) == text, "A rejected file must not change");
    }
    fs::remove(data);
    fs::create_directory(data);
    const RunResult result = launch(folder, "6\n");
    expect(result.exitCode == 1 && contains(result.err, "must be a regular file"), result.err);
    expect(fs::is_directory(data), "The folder named incidents.txt must be left alone");
    expect(!hasTemporarySaves(folder), "Temporary save files were left behind");
}

void checkFailedSaves(const fs::path& folder) {
    const fs::path data = folder / "incidents.txt";
    runTerminal(folder, "1\nPrevious record\nws-01\n2\nEvidence\n6\n");
    const std::string original = readFile(data);

    // The child can read the old file, but its temporary save is too large to write.
    const RunResult retry = launch(folder, "4\n1\n3\n6\n1\n2\n", true);
    expect(retry.exitCode == 0, retry.err);
    expect(countOf(retry.out, "Save failed (1 Retry") == 2, retry.out);
    expect(contains(retry.out, "Exited without saving."), retry.out);
    expect(contains(retry.err, "Could not finish writing the temporary save file."), retry.err);
    expect(readFile(data) == original, "A failed save must keep the previous file");

    const RunResult eof = launch(folder, "4\n1\n3\n", true);
    expect(eof.exitCode == 1 && contains(eof.err, "Input ended with unsaved changes."), eof.err);
    expect(!contains(eof.out, "Save failed (1 Retry"), eof.out);
    expect(readFile(data) == original, "A failed save must keep the previous file");
    expect(!hasTemporarySaves(folder), "Temporary save files were left behind");
}

void checkNetworkFeatures(const fs::path& folder) {
    const fs::path network = folder / "network.txt";

    // Without a network file, the graph options explain what is missing and the rest still work.
    std::string output = runTerminal(folder, "10\n11\n12\n6\n");
    expect(contains(output, "No incidents recorded."), output);
    expect(countOf(output, "No network map loaded. Place network.txt in the working directory and restart.") == 2,
           output);

    writeFile(network, readFile(examples / "network.txt"));
    const std::vector<std::string> lines = {
        "1", "Ransomware", "ws-07", "1", "Files renamed",
        "1", "Admin logins", "server-test", "2", "Failed attempts",
        "1", "Session", "ws-15", "2", "Review",
        "1", "Second ransomware alert", "ws-07", "3", "Follow-up",
        "1", "Printer", "printer-9", "4", "Not on the map",
        "4", "3", "3",                                  // Resolve #3 so blast radius skips it
        "10",                                           // Devices A-Z from the AVL tree
        "11", "1", "2",                                 // Blast radius from #1 within 2 hops
        "11", "1", "1",                                 // Within 1 hop
        "11", "42",                                     // Missing incident
        "11", "5",                                      // Device not on the map
        "11", "1", "9",                                 // Invalid hop count
        "12", "ws-07", "dc-01",                         // Cheapest path
        "12", "dc-01", "dc-01",                         // Same device
        "12", "ws-07", "dc-99",                         // Unknown target
        "12", " ",                                      // Blank device
        "6",
    };
    output = runTerminal(folder, join(lines) + "\n");
    expect(contains(output, "Incidents by device (A-Z)\nprinter-9 | #5\nserver-test | #2\nws-07 | #1, #4\n"
                            "ws-15 | #3\nDevice tree: 4 devices, height 3"),
           output);
    expect(contains(output, "Blast radius from ws-07 (incident #1), up to 2 hops\n0 hops: ws-07 | active #1, #4\n"
                            "1 hop: core-switch | no active incidents\n2 hops: ws-15 | no active incidents\n"
                            "2 hops: ws-22 | no active incidents\n2 hops: mail-gw | no active incidents\n"
                            "2 hops: vpn-gw | no active incidents\n2 hops: server-test | active #2\n"
                            "2 hops: file-srv | no active incidents\n2 hops: dc-01 | no active incidents\n"),
           output);
    expect(contains(output, "Blast radius from ws-07 (incident #1), up to 1 hop\n0 hops: ws-07 | active #1, #4\n"
                            "1 hop: core-switch | no active incidents\n\n"),
           output);
    expect(contains(output, "Incident #42 was not found."), output);
    expect(contains(output, "Device printer-9 is not on the network map."), output);
    expect(countOf(output, "Invalid input.") == 1, output);
    expect(contains(output, "Cheapest path (cost 6, 3 links): ws-07 -> core-switch -> server-test -> dc-01"), output);
    expect(contains(output, "Cheapest path (cost 0, 0 links): dc-01"), output);
    expect(contains(output, "Device dc-99 is not on the network map."), output);
    expect(contains(output, "A device name is required."), output);

    // The device index is rebuilt from the saved records after a restart.
    const std::string restarted = runTerminal(folder, "10\n8\n6\n");
    expect(contains(restarted, "ws-07 | #1, #4\nws-15 | #3\nDevice tree: 4 devices, height 3"), restarted);
    expect(contains(restarted, "Hash table: 5 records in 17 buckets (load factor 0.29)"), restarted);

    // A malformed network file stops startup, names the file, and is left untouched.
    const std::vector<std::pair<std::string, std::string>> badNetworks = {
        {"CYBER_NETWORK 2\n", "unsupported network format"},
        {"CYBER_NETWORK 1\n\"a\" \"b\"\n", "Malformed network link 1"},
        {"CYBER_NETWORK 1\n\"a\" \"b\" 1\n\"a\" \"a\" 1\n", "Invalid network link 2: a device cannot link to itself."},
        {"CYBER_NETWORK 1\n\"a\" \"b\" 0\n", "cost must be from 1 to 1000"},
        {"CYBER_NETWORK 1\n\"a\" \"b\" 1 extra\n", "Extra fields in network link 1"},
    };
    for (const auto& [text, message] : badNetworks) {
        writeFile(network, text);
        const RunResult result = launch(folder, "6\n");
        expect(result.exitCode == 1 && contains(result.err, message) && contains(result.err, "(network.txt)"),
               message + " expected, got: " + result.err);
        expect(!contains(result.out, "Add incident"), "The menu must not open for a bad network file");
        expect(readFile(network) == text, "A rejected network file must not change");
    }
}

void checkDuplicatesAndArchive(const fs::path& folder) {
    const std::vector<std::string> lines = {
        "13",                                                   // Empty archive
        "1", "Failed admin logins", "server-test", "2", "Five failures",
        "1", "Failed admin login attempts", "server-test", "2", "More failures",
        "1", "Phishing email", "mailbox-test", "3", "Reported link",
        "13", "6",
    };
    const std::string output = runTerminal(folder, join(lines) + "\n");
    expect(contains(output, "No incidents recorded."), output);
    expect(contains(output, "Added incident #2.\nPossible duplicate of #1 Failed admin logins (83% similar title)\n"),
           output);
    expect(countOf(output, "Possible duplicate") == 1, "Unrelated titles must not be flagged");
    expect(contains(output, "Archive compression (Huffman coding)\nIncident text: "), output);
    expect(contains(output, "Huffman size: 613 bits (54% of fixed size)\nDecoded text matches original: yes\n"), output);
    expect(contains(output, "Most common symbols:\n  'e' x17 -> 010\n"), output);
    expect(contains(output, "Choice (1-13): "), output);
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " path/to/cyber_incident_desk\n";
        return 2;
    }
    program = fs::weakly_canonical(fs::absolute(argv[1]));
    examples = projectRoot(program) / "examples";

    const std::vector<std::pair<const char*, void (*)(const fs::path&)>> checks = {
        {"demo", checkDemo},
        {"invalid input", checkInvalidInput},
        {"end of input", checkEndOfInput},
        {"save and restart", checkSaveAndRestart},
        {"filters and summary", checkFiltersAndSummary},
        {"rejected files", checkRejectedFiles},
        {"failed saves", checkFailedSaves},
        {"network features", checkNetworkFeatures},
        {"duplicates and archive", checkDuplicatesAndArchive},
    };
    for (const auto& [name, check] : checks) {
        TempDir folder("incident-desk-test-");  // Each group gets its own empty working folder
        try {
            check(folder.path());
        } catch (const std::exception& error) {
            std::cerr << "Terminal test failed (" << name << "): " << error.what() << '\n';
            return 1;
        }
    }
    std::cout << checks.size() << " terminal test groups passed.\n";
    return 0;
}
