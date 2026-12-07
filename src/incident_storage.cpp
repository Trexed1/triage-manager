#include "incident_storage.h"

#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <unistd.h>

namespace {

constexpr char formatHeader[] = "CYBER_INCIDENT_DESK 1";

bool parseInteger(const std::string& text, int& value) {
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

bool readQuotedField(std::istream& line, std::string& field) {
    if (line.peek() != ' ' && line.peek() != '\t') {
        return false;
    }
    line >> std::ws;
    return line.peek() == '"' && static_cast<bool>(line >> std::quoted(field));
}

Incident parseRecord(const std::string& text, int recordNumber) {
    std::istringstream line(text);
    Incident incident{};
    std::string idField, severityField, statusField;
    int severity, status;
    if (!(line >> idField >> severityField >> statusField) ||
        !parseInteger(idField, incident.id) || !parseInteger(severityField, severity) ||
        !parseInteger(statusField, status) || !readQuotedField(line, incident.title) ||
        !readQuotedField(line, incident.device) || !readQuotedField(line, incident.description)) {
        throw std::runtime_error("Malformed incident record " + std::to_string(recordNumber));
    }
    line >> std::ws;
    if (!line.eof()) {
        throw std::runtime_error("Extra fields in incident record " + std::to_string(recordNumber));
    }
    incident.severity = static_cast<Severity>(severity);
    incident.status = static_cast<Status>(status);
    return incident;
}

}  // namespace

IncidentDesk loadIncidents(const std::filesystem::path& path) {
    std::error_code error;
    const auto fileStatus = std::filesystem::symlink_status(path, error);
    if (fileStatus.type() == std::filesystem::file_type::not_found) {
        return IncidentDesk{};
    }
    if (error) {
        throw std::system_error(error, "Could not inspect the saved file");
    }
    if (!std::filesystem::is_regular_file(fileStatus)) {
        throw std::runtime_error("The data path must be a regular file.");
    }

    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open the saved file for reading.");
    }
    std::string line;
    if (!std::getline(input, line) || line != formatHeader) {
        throw std::runtime_error("Missing or unsupported save format. Expected CYBER_INCIDENT_DESK 1.");
    }
    int count;
    if (!std::getline(input, line) || !parseInteger(line, count) || count < 0) {
        throw std::runtime_error("Invalid or missing incident count.");
    }

    std::vector<Incident> incidents;
    for (int index = 0; index < count; ++index) {
        if (!std::getline(input, line)) {
            throw std::runtime_error("Incomplete save file at incident record " + std::to_string(index + 1));
        }
        incidents.push_back(parseRecord(line, index + 1));
    }
    input >> std::ws;
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Unexpected data or read error after the incident records.");
    }
    return IncidentDesk(std::move(incidents));
}

void saveIncidents(const std::filesystem::path& path, const IncidentDesk& desk) {
    const auto incidents = desk.filterRecords();
    std::ostringstream output;
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output << formatHeader << '\n' << incidents.size() << '\n';
    for (const Incident* incident : incidents) {
        output << incident->id << ' ' << static_cast<int>(incident->severity) << ' '
               << static_cast<int>(incident->status) << ' ' << std::quoted(incident->title) << ' '
               << std::quoted(incident->device) << ' ' << std::quoted(incident->description) << '\n';
    }
    const std::string data = output.str();

    // A unique temporary file beside the destination allows same-directory replacement.
    std::string tempName = path.string() + ".tmp.XXXXXX";
    const int descriptor = mkstemp(tempName.data());
    if (descriptor == -1) {
        throw std::system_error(errno, std::generic_category(), "Could not create a temporary save file");
    }
    std::FILE* temp = fdopen(descriptor, "wb");
    if (!temp) {
        const int error = errno;
        close(descriptor);
        std::remove(tempName.c_str());
        throw std::system_error(error, std::generic_category(), "Could not open the temporary save file");
    }

    const bool written = std::fwrite(data.data(), 1, data.size(), temp) == data.size();
    const bool closed = std::fclose(temp) == 0;
    if (!written || !closed) {
        std::remove(tempName.c_str());
        throw std::runtime_error("Could not finish writing the temporary save file.");
    }

    std::error_code error;
    std::filesystem::rename(tempName, path, error);
    if (error) {
        std::remove(tempName.c_str());
        throw std::system_error(error, "Could not replace the saved file");
    }
}
