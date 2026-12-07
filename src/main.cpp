#include "incident_storage.h"

#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

const std::filesystem::path dataPath = "incidents.txt";

const char* severityName(Severity severity) {
    switch (severity) {
        case Severity::Critical: return "Critical";
        case Severity::High: return "High";
        case Severity::Medium: return "Medium";
        case Severity::Low: return "Low";
    }
    return "Unknown";
}

const char* statusName(Status status) {
    switch (status) {
        case Status::Open: return "Open";
        case Status::InProgress: return "In Progress";
        case Status::Resolved: return "Resolved";
    }
    return "Unknown";
}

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
        const Incident& incident = desk.add(std::move(title), std::move(device),
                                            static_cast<Severity>(severity), std::move(description));
        std::cout << "Added incident #" << incident.id << ".\n";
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

int runTerminal(IncidentDesk& desk) {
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
                  << "9. Save\n";

        int choice;
        if (!readNumber("Choice (1-9): ", 1, 9, choice)) {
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
        }
    }
    return finishSession(desk, dirty).value();
}

}  // namespace

int main() {
    try {
        IncidentDesk desk = loadIncidents(dataPath);
        return runTerminal(desk);
    } catch (const std::exception& error) {
        std::cerr << "Cyber Incident Desk error (" << dataPath.string() << "): " << error.what() << '\n';
        return 1;
    }
}
