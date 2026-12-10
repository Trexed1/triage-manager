#include "incident_storage.h"
#include "text_algorithms.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

const std::filesystem::path dataPath = "incidents.txt";
const std::filesystem::path networkPath = "network.txt";

bool readNumber(const char* prompt, int minimum, int maximum, int& value) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return false;
    }

    std::istringstream input(line);
    char extra;
    if (!(input >> value) || (input >> extra) || value < minimum || value > maximum) {
        std::cout << "Invalid input. Enter a whole number in the allowed range.\n";
        return false;
    }
    return true;
}

bool readRequiredText(const char* prompt, std::string& value) {
    std::cout << prompt;
    if (!std::getline(std::cin, value)) {
        return false;
    }
    if (!hasRequiredText(value)) {
        std::cout << "This field is required. Incident was not added.\n";
        return false;
    }
    return true;
}

bool addIncident(IncidentDesk& desk) {
    std::string title, device, description;
    int severity;
    if (!readRequiredText("Title: ", title) ||
        !readRequiredText("Affected device or IP: ", device) ||
        !readNumber("Severity (1 Critical, 2 High, 3 Medium, 4 Low): ", 1, 4, severity) ||
        !readRequiredText("Description or evidence note: ", description)) {
        return false;
    }

    try {
        // Check for likely duplicates before the new report joins the active list.
        const auto similar = similarActiveIncidents(desk, title);
        const Incident& incident = desk.add(std::move(title), std::move(device),
                                            static_cast<Severity>(severity), std::move(description));
        std::cout << "Added incident #" << incident.id << ".\n";
        for (const SimilarIncident& match : similar) {
            std::cout << "Possible duplicate of #" << match.incident->id << " " << match.incident->title << " ("
                      << static_cast<int>(match.similarity * 100 + 0.5) << "% similar title)\n";
        }
        return true;
    } catch (const std::overflow_error& error) {
        std::cout << error.what() << '\n';
        return false;
    }
}

void printRecords(const std::vector<const Incident*>& incidents) {
    for (const Incident* incident : incidents) {
        std::cout << '#' << incident->id << " | " << incident->title << " | "
                  << severityName(incident->severity) << " | " << statusName(incident->status) << '\n';
    }
}

void listActive(const IncidentDesk& desk) {
    const auto incidents = desk.activeRecords();
    if (incidents.empty()) {
        std::cout << "No active incidents.\n";
        return;
    }

    std::cout << "Active incidents\n";
    printRecords(incidents);
}

void printNotFound(int id) {
    std::cout << "Incident #" << id << " was not found.\n";
}

void findIncident(const IncidentDesk& desk) {
    int id;
    if (!readNumber("Incident ID (positive integer): ", 1, std::numeric_limits<int>::max(), id)) {
        return;
    }

    const Incident* incident = desk.find(id);
    if (!incident) {
        printNotFound(id);
        return;
    }
    std::cout << "Incident #" << incident->id << '\n'
              << "Title: " << incident->title << '\n'
              << "Affected device or IP: " << incident->device << '\n'
              << "Severity: " << severityName(incident->severity) << '\n'
              << "Status: " << statusName(incident->status) << '\n'
              << "Description: " << incident->description << '\n';
}

bool changeStatus(IncidentDesk& desk) {
    int id, choice;
    if (!readNumber("Incident ID (positive integer): ", 1, std::numeric_limits<int>::max(), id) ||
        !readNumber("New status (1 Open, 2 In Progress, 3 Resolved): ", 1, 3, choice)) {
        return false;
    }

    const Status status = static_cast<Status>(choice);
    switch (desk.changeStatus(id, status)) {
        case StatusChange::Changed:
            std::cout << "Incident #" << id << " marked " << statusName(status) << ".\n";
            return true;
        case StatusChange::NotFound:
            printNotFound(id);
            break;
        case StatusChange::Unchanged:
            std::cout << "Incident #" << id << " is already " << statusName(status) << ".\n";
            break;
        case StatusChange::Invalid:
            std::cout << "Invalid status.\n";
            break;
    }
    return false;
}

bool undoChange(IncidentDesk& desk) {
    const Incident* incident = desk.undo();
    if (!incident) {
        std::cout << "No status changes to undo.\n";
        return false;
    }
    std::cout << "Restored incident #" << incident->id << " to "
              << statusName(incident->status) << ".\n";
    return true;
}

void filterIncidents(const IncidentDesk& desk) {
    int severityChoice, statusChoice;
    if (!readNumber("Severity (0 All, 1 Critical, 2 High, 3 Medium, 4 Low): ", 0, 4, severityChoice) ||
        !readNumber("Status (0 All, 1 Open, 2 In Progress, 3 Resolved): ", 0, 3, statusChoice)) {
        return;
    }

    std::optional<Severity> severity;
    if (severityChoice != 0) {
        severity = static_cast<Severity>(severityChoice);
    }
    std::optional<Status> status;
    if (statusChoice != 0) {
        status = static_cast<Status>(statusChoice);
    }
    const auto matches = desk.filterRecords(severity, status);
    if (matches.empty()) {
        std::cout << "No incidents match those filters.\n";
        return;
    }
    std::cout << "Matching incidents (by ID)\n";
    printRecords(matches);
}

void viewSummary(const IncidentDesk& desk) {
    const auto counts = desk.summary();
    std::cout << "Incident summary\n"
              << "Total incidents: " << counts.total() << '\n'
              << "Open: " << counts.open << '\n'
              << "In Progress: " << counts.inProgress << '\n'
              << "Resolved: " << counts.resolved << '\n'
              << "Active: " << counts.active() << '\n';
    for (std::size_t index = 0; index < counts.bySeverity.size(); ++index) {
        std::cout << severityName(static_cast<Severity>(index + 1)) << ": " << counts.bySeverity[index] << '\n';
    }
    std::cout << "Hash table: " << counts.total() << " records in " << counts.hashBuckets
              << " buckets (load factor " << std::fixed << std::setprecision(2) << counts.loadFactor
              << std::defaultfloat << ")\n";
}

void printIds(const std::vector<int>& ids) {
    for (std::size_t index = 0; index < ids.size(); ++index) {
        std::cout << (index == 0 ? "#" : ", #") << ids[index];
    }
}

void listByDevice(const IncidentDesk& desk) {
    const auto devices = desk.devicesInOrder();
    if (devices.empty()) {
        std::cout << "No incidents recorded.\n";
        return;
    }
    std::cout << "Incidents by device (A-Z)\n";
    for (const auto& entry : devices) {
        std::cout << entry.device << " | ";
        printIds(entry.ids);
        std::cout << '\n';
    }
    std::cout << "Device tree: " << devices.size() << " devices, height " << desk.deviceTreeHeight() << '\n';
}

bool requireNetwork(const NetworkMap& network) {
    if (network.empty()) {
        std::cout << "No network map loaded. Place " << networkPath.string()
                  << " in the working directory and restart.\n";
        return false;
    }
    return true;
}

void printNotOnMap(const std::string& device) {
    std::cout << "Device " << device << " is not on the network map.\n";
}

void showBlastRadius(const IncidentDesk& desk, const NetworkMap& network) {
    if (!requireNetwork(network)) {
        return;
    }
    int id, maxHops;
    if (!readNumber("Incident ID (positive integer): ", 1, std::numeric_limits<int>::max(), id)) {
        return;
    }
    const Incident* incident = desk.find(id);
    if (!incident) {
        printNotFound(id);
        return;
    }
    if (!network.contains(incident->device)) {
        printNotOnMap(incident->device);
        return;
    }
    if (!readNumber("Maximum hops (1-5): ", 1, 5, maxHops)) {
        return;
    }

    std::cout << "Blast radius from " << incident->device << " (incident #" << id << "), up to "
              << maxHops << (maxHops == 1 ? " hop\n" : " hops\n");
    for (const ExposedDevice& exposed : blastRadius(desk, network, incident->device, maxHops)) {
        std::cout << exposed.hops << (exposed.hops == 1 ? " hop: " : " hops: ") << exposed.device << " | ";
        if (exposed.activeIncidents.empty()) {
            std::cout << "no active incidents";
        } else {
            std::vector<int> ids;
            for (const Incident* active : exposed.activeIncidents) {
                ids.push_back(active->id);
            }
            std::cout << "active ";
            printIds(ids);
        }
        std::cout << '\n';
    }
}

std::string printableSymbol(char symbol) {
    if (symbol == ' ') return "space";
    if (symbol == '\n') return "newline";
    return std::string("'") + symbol + "'";
}

void showArchiveReport(const IncidentDesk& desk) {
    const ArchiveReport report = archiveReport(desk);
    if (report.characters == 0) {
        std::cout << "No incidents recorded.\n";
        return;
    }
    std::cout << "Archive compression (Huffman coding)\n"
              << "Incident text: " << report.characters << " characters, " << report.distinctSymbols
              << " distinct symbols\n"
              << "Fixed 8-bit size: " << report.fixedBits << " bits\n"
              << "Huffman size: " << report.huffmanBits << " bits ("
              << static_cast<int>(100.0 * report.huffmanBits / report.fixedBits + 0.5) << "% of fixed size)\n"
              << "Decoded text matches original: " << (report.roundTrip ? "yes" : "no") << '\n'
              << "Most common symbols:\n";
    for (const auto& symbol : report.commonSymbols) {
        std::cout << "  " << printableSymbol(symbol.symbol) << " x" << symbol.count << " -> " << symbol.code << '\n';
    }
}

bool readDevice(const char* prompt, std::string& device) {
    std::cout << prompt;
    if (!std::getline(std::cin, device)) {
        return false;
    }
    if (!hasRequiredText(device)) {
        std::cout << "A device name is required.\n";
        return false;
    }
    return true;
}

void showCheapestPath(const NetworkMap& network) {
    if (!requireNetwork(network)) {
        return;
    }
    std::string from, to;
    if (!readDevice("Start device: ", from) || !readDevice("Target device: ", to)) {
        return;
    }
    for (const std::string* device : {&from, &to}) {
        if (!network.contains(*device)) {
            printNotOnMap(*device);
            return;
        }
    }

    const auto path = network.cheapestPath(from, to);
    if (!path) {
        std::cout << "No path connects " << from << " and " << to << ".\n";
        return;
    }
    std::cout << "Cheapest path (cost " << path->cost << ", " << path->devices.size() - 1
              << (path->devices.size() == 2 ? " link): " : " links): ");
    for (std::size_t index = 0; index < path->devices.size(); ++index) {
        std::cout << (index == 0 ? "" : " -> ") << path->devices[index];
    }
    std::cout << '\n';
}

bool trySave(const IncidentDesk& desk) {
    try {
        saveIncidents(dataPath, desk);
        std::cout << "Saved incidents to " << dataPath.string() << ".\n";
        return true;
    } catch (const std::exception& error) {
        std::cerr << "Could not save incidents to " << dataPath.string() << ": " << error.what() << '\n';
        return false;
    }
}

// An empty result returns to the menu. A number ends the session with that exit code.
std::optional<int> finishSession(const IncidentDesk& desk, bool dirty) {
    while (dirty && !trySave(desk)) {
        int choice = 0;
        while (std::cin && !readNumber("Save failed (1 Retry, 2 Exit without saving, 3 Return to menu): ",
                                      1, 3, choice)) {
        }
        if (!std::cin) {
            std::cerr << "Input ended with unsaved changes.\n";
            return 1;
        }
        if (choice == 2) {
            std::cout << "Exited without saving.\n";
            break;
        }
        if (choice == 3) {
            return std::nullopt;
        }
    }
    std::cout << "\nGoodbye.\n";
    return 0;
}

int runTerminal(IncidentDesk& desk, const NetworkMap& network) {
    std::cout << "Cyber Incident Desk\n";
    bool dirty = false;
    while (std::cin) {
        std::cout << "\n1. Add incident\n"
                  << "2. List active incidents\n"
                  << "3. Find incident by ID\n"
                  << "4. Change status or resolve\n"
                  << "5. Undo latest status change\n"
                  << "6. Exit\n"
                  << "7. Filter incidents\n"
                  << "8. View summary\n"
                  << "9. Save\n"
                  << "10. List incidents by device\n"
                  << "11. Blast radius from an incident\n"
                  << "12. Cheapest path between devices\n"
                  << "13. Archive compression report\n";

        int choice;
        if (!readNumber("Choice (1-13): ", 1, 13, choice)) {
            continue;
        }
        switch (choice) {
            case 1:
                if (addIncident(desk)) dirty = true;
                break;
            case 2: listActive(desk); break;
            case 3: findIncident(desk); break;
            case 4:
                if (changeStatus(desk)) dirty = true;
                break;
            case 5:
                if (undoChange(desk)) dirty = true;
                break;
            case 6:
                if (const auto exitCode = finishSession(desk, dirty)) return *exitCode;
                break;
            case 7: filterIncidents(desk); break;
            case 8: viewSummary(desk); break;
            case 9:
                if (trySave(desk)) dirty = false;
                break;
            case 10: listByDevice(desk); break;
            case 11: showBlastRadius(desk, network); break;
            case 12: showCheapestPath(network); break;
            case 13: showArchiveReport(desk); break;
        }
    }
    return finishSession(desk, dirty).value();
}

}  // namespace

int main() {
    // Names the file being read when an error occurs, so the message points to the right one.
    const std::filesystem::path* source = &dataPath;
    try {
        IncidentDesk desk = loadIncidents(dataPath);
        source = &networkPath;
        const NetworkMap network = loadNetwork(networkPath);
        source = &dataPath;
        return runTerminal(desk, network);
    } catch (const std::exception& error) {
        std::cerr << "Cyber Incident Desk error (" << source->string() << "): " << error.what() << '\n';
        return 1;
    }
}
