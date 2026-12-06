#include "incident_desk.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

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
    if (value.find_first_not_of(" \t\r\n\f\v") == std::string::npos) {
        std::cout << "This field is required. Incident was not added.\n";
        return false;
    }
    return true;
}

void addIncident(IncidentDesk& desk) {
    std::string title, device, description;
    int severity;
    if (!readRequiredText("Title: ", title) ||
        !readRequiredText("Affected device or IP: ", device) ||
        !readNumber("Severity (1 Critical, 2 High, 3 Medium, 4 Low): ", 1, 4, severity) ||
        !readRequiredText("Description or evidence note: ", description)) {
        return;
    }

    try {
        const Incident& incident = desk.add(std::move(title), std::move(device),
                                            static_cast<Severity>(severity), std::move(description));
        std::cout << "Added incident #" << incident.id << ".\n";
    } catch (const std::overflow_error& error) {
        std::cout << error.what() << '\n';
    }
}

void listActive(const IncidentDesk& desk) {
    const auto incidents = desk.activeRecords();
    if (incidents.empty()) {
        std::cout << "No active incidents.\n";
        return;
    }

    std::cout << "Active incidents\n";
    for (const Incident* incident : incidents) {
        std::cout << '#' << incident->id << " | " << incident->title << " | "
                  << severityName(incident->severity) << " | " << statusName(incident->status) << '\n';
    }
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

void changeStatus(IncidentDesk& desk) {
    int id, choice;
    if (!readNumber("Incident ID (positive integer): ", 1, std::numeric_limits<int>::max(), id) ||
        !readNumber("New status (1 Open, 2 In Progress, 3 Resolved): ", 1, 3, choice)) {
        return;
    }

    const Status status = static_cast<Status>(choice);
    switch (desk.changeStatus(id, status)) {
        case StatusChange::Changed:
            std::cout << "Incident #" << id << " marked " << statusName(status) << ".\n";
            break;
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
}

void undoChange(IncidentDesk& desk) {
    const Incident* incident = desk.undo();
    if (!incident) {
        std::cout << "No status changes to undo.\n";
        return;
    }
    std::cout << "Restored incident #" << incident->id << " to "
              << statusName(incident->status) << ".\n";
}

}  // namespace

int main() {
    IncidentDesk desk;
    std::cout << "Cyber Incident Desk\n";
    bool running = true;
    while (running && std::cin) {
        std::cout << "\n1. Add incident\n"
                  << "2. List active incidents\n"
                  << "3. Find incident by ID\n"
                  << "4. Change status or resolve\n"
                  << "5. Undo latest status change\n"
                  << "6. Exit\n";

        int choice;
        if (!readNumber("Choice (1-6): ", 1, 6, choice)) {
            continue;
        }
        switch (choice) {
            case 1: addIncident(desk); break;
            case 2: listActive(desk); break;
            case 3: findIncident(desk); break;
            case 4: changeStatus(desk); break;
            case 5: undoChange(desk); break;
            case 6: running = false; break;
        }
    }
    std::cout << "\nGoodbye.\n";
}
