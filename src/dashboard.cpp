// Cyber Incident Desk dashboard: a second front end for the same core as the terminal app.
// It loads incidents.txt and network.txt, then answers requests from dashboard/index.html.
// Every request calls ordinary IncidentDesk or NetworkMap functions and returns JSON.

#include "incident_storage.h"
#include "network_map.h"
#include "text_algorithms.h"
#include "web_server.h"

#include <unistd.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

const std::filesystem::path dataPath = "incidents.txt";
const std::filesystem::path networkPath = "network.txt";

// Everything the routes need. main() owns these objects; this struct only refers to them.
struct DashboardState {
    IncidentDesk& desk;
    const NetworkMap& network;
    const std::string& page;  // The HTML file, read once at startup.
};

// ---------- JSON output ----------

std::string jsonString(const std::string& text) {
    std::string out = "\"";
    for (char letter : text) {
        switch (letter) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(letter) < 0x20) {
                    char escaped[8];
                    std::snprintf(escaped, sizeof(escaped), "\\u%04x", letter);
                    out += escaped;
                } else {
                    out += letter;
                }
        }
    }
    return out + "\"";
}

std::string incidentJson(const Incident& incident) {
    return "{\"id\":" + std::to_string(incident.id) +
           ",\"title\":" + jsonString(incident.title) +
           ",\"device\":" + jsonString(incident.device) +
           ",\"severity\":" + jsonString(severityName(incident.severity)) +
           ",\"severityLevel\":" + std::to_string(static_cast<int>(incident.severity)) +
           ",\"status\":" + jsonString(statusName(incident.status)) +
           ",\"statusLevel\":" + std::to_string(static_cast<int>(incident.status)) +
           ",\"description\":" + jsonString(incident.description) + "}";
}

std::string incidentListJson(const std::vector<const Incident*>& incidents) {
    std::string out = "[";
    for (std::size_t index = 0; index < incidents.size(); ++index) {
        out += (index ? "," : "") + incidentJson(*incidents[index]);
    }
    return out + "]";
}

std::string idListJson(const std::vector<int>& ids) {
    std::string out = "[";
    for (std::size_t index = 0; index < ids.size(); ++index) {
        out += (index ? "," : "") + std::to_string(ids[index]);
    }
    return out + "]";
}

HttpResponse ok(const std::string& json) {
    return {200, "application/json; charset=utf-8", json};
}

HttpResponse fail(int status, const std::string& message) {
    return {status, "application/json; charset=utf-8", "{\"error\":" + jsonString(message) + "}"};
}

// ---------- Reading request fields ----------

std::string field(const HttpRequest& request, const std::string& name) {
    const auto found = request.params.find(name);
    return found == request.params.end() ? "" : found->second;
}

bool numberField(const HttpRequest& request, const std::string& name, int minimum, int maximum, int& value) {
    const std::string text = field(request, name);
    std::istringstream input(text);
    char extra;
    return !text.empty() && (input >> value) && !(input >> extra) && value >= minimum && value <= maximum;
}

// ---------- Saving after each change ----------

// The dashboard saves after every successful change, so stopping it never loses work.
// The undo history stays in memory, as in the terminal app.
std::string savedJson(const IncidentDesk& desk) {
    try {
        saveIncidents(dataPath, desk);
        return "\"saved\":true";
    } catch (const std::exception& error) {
        return "\"saved\":false,\"saveError\":" + jsonString(error.what());
    }
}

// ---------- Routes ----------

HttpResponse state(const DashboardState& app) {
    const IncidentSummary counts = app.desk.summary();
    std::ostringstream loadFactor;
    loadFactor.precision(2);
    loadFactor << std::fixed << counts.loadFactor;

    std::string json = "{\"summary\":{\"total\":" + std::to_string(counts.total()) +
                       ",\"active\":" + std::to_string(counts.active()) +
                       ",\"open\":" + std::to_string(counts.open) +
                       ",\"inProgress\":" + std::to_string(counts.inProgress) +
                       ",\"resolved\":" + std::to_string(counts.resolved) +
                       ",\"critical\":" + std::to_string(counts.bySeverity[0]) +
                       ",\"high\":" + std::to_string(counts.bySeverity[1]) +
                       ",\"medium\":" + std::to_string(counts.bySeverity[2]) +
                       ",\"low\":" + std::to_string(counts.bySeverity[3]) +
                       ",\"buckets\":" + std::to_string(counts.hashBuckets) +
                       ",\"loadFactor\":" + loadFactor.str() + "}";

    json += ",\"active\":" + incidentListJson(app.desk.activeRecords());

    json += ",\"devices\":[";
    const auto devices = app.desk.devicesInOrder();
    for (std::size_t index = 0; index < devices.size(); ++index) {
        json += (index ? "," : "") + std::string("{\"device\":") + jsonString(devices[index].device) +
                ",\"ids\":" + idListJson(devices[index].ids) + "}";
    }
    json += "],\"deviceTreeHeight\":" + std::to_string(app.desk.deviceTreeHeight());

    json += ",\"network\":[";
    const auto& names = app.network.devices();
    for (std::size_t index = 0; index < names.size(); ++index) {
        json += (index ? "," : "") + jsonString(names[index]);
    }
    return ok(json + "]}");
}

HttpResponse findIncident(const DashboardState& app, const HttpRequest& request) {
    int id;
    if (!numberField(request, "id", 1, 2147483647, id)) {
        return fail(400, "Enter a positive incident ID.");
    }
    const Incident* incident = app.desk.find(id);
    if (!incident) {
        return fail(404, "Incident #" + std::to_string(id) + " was not found.");
    }
    return ok("{\"incident\":" + incidentJson(*incident) + "}");
}

HttpResponse filterIncidents(const DashboardState& app, const HttpRequest& request) {
    int severityChoice, statusChoice;
    if (!numberField(request, "severity", 0, 4, severityChoice) ||
        !numberField(request, "status", 0, 3, statusChoice)) {
        return fail(400, "Choose a severity and status.");
    }
    std::optional<Severity> severity;
    if (severityChoice != 0) severity = static_cast<Severity>(severityChoice);
    std::optional<Status> status;
    if (statusChoice != 0) status = static_cast<Status>(statusChoice);
    return ok("{\"incidents\":" + incidentListJson(app.desk.filterRecords(severity, status)) + "}");
}

HttpResponse addIncident(DashboardState& app, const HttpRequest& request) {
    const std::string title = field(request, "title");
    const std::string device = field(request, "device");
    const std::string description = field(request, "description");
    int severity;
    if (!hasRequiredText(title) || !hasRequiredText(device) || !hasRequiredText(description)) {
        return fail(400, "Title, device, and evidence note are all required.");
    }
    if (!numberField(request, "severity", 1, 4, severity)) {
        return fail(400, "Choose a severity.");
    }
    try {
        // Likely duplicates are found before the new report joins the active list.
        const auto similar = similarActiveIncidents(app.desk, title);
        const Incident& added = app.desk.add(title, device, static_cast<Severity>(severity), description);
        std::string matches = "[";
        for (std::size_t index = 0; index < similar.size(); ++index) {
            matches += (index ? "," : "") + std::string("{\"id\":") + std::to_string(similar[index].incident->id) +
                       ",\"title\":" + jsonString(similar[index].incident->title) +
                       ",\"percent\":" + std::to_string(static_cast<int>(similar[index].similarity * 100 + 0.5)) + "}";
        }
        return ok("{\"incident\":" + incidentJson(added) + ",\"similar\":" + matches + "]," +
                  savedJson(app.desk) + "}");
    } catch (const std::exception& error) {
        return fail(400, error.what());
    }
}

HttpResponse changeStatus(DashboardState& app, const HttpRequest& request) {
    int id, choice;
    if (!numberField(request, "id", 1, 2147483647, id) || !numberField(request, "status", 1, 3, choice)) {
        return fail(400, "Choose an incident and a status.");
    }
    const Status status = static_cast<Status>(choice);
    switch (app.desk.changeStatus(id, status)) {
        case StatusChange::Changed:
            return ok("{\"incident\":" + incidentJson(*app.desk.find(id)) + "," + savedJson(app.desk) + "}");
        case StatusChange::NotFound:
            return fail(404, "Incident #" + std::to_string(id) + " was not found.");
        case StatusChange::Unchanged:
            return fail(400, "Incident #" + std::to_string(id) + " is already " + statusName(status) + ".");
        case StatusChange::Invalid:
            break;
    }
    return fail(400, "Invalid status.");
}

HttpResponse undoChange(DashboardState& app) {
    const Incident* restored = app.desk.undo();
    if (!restored) {
        return fail(400, "No status changes to undo.");
    }
    return ok("{\"incident\":" + incidentJson(*restored) + "," + savedJson(app.desk) + "}");
}

HttpResponse blast(const DashboardState& app, const HttpRequest& request) {
    if (app.network.empty()) {
        return fail(400, "No network map loaded. Place network.txt in the working directory and restart.");
    }
    int id, hops;
    if (!numberField(request, "id", 1, 2147483647, id) || !numberField(request, "hops", 1, 5, hops)) {
        return fail(400, "Choose an incident and 1 to 5 hops.");
    }
    const Incident* incident = app.desk.find(id);
    if (!incident) {
        return fail(404, "Incident #" + std::to_string(id) + " was not found.");
    }
    if (!app.network.contains(incident->device)) {
        return fail(400, "Device " + incident->device + " is not on the network map.");
    }
    std::string json = "{\"from\":" + jsonString(incident->device) + ",\"devices\":[";
    const auto exposed = blastRadius(app.desk, app.network, incident->device, hops);
    for (std::size_t index = 0; index < exposed.size(); ++index) {
        std::vector<int> ids;
        for (const Incident* active : exposed[index].activeIncidents) ids.push_back(active->id);
        json += (index ? "," : "") + std::string("{\"device\":") + jsonString(exposed[index].device) +
                ",\"hops\":" + std::to_string(exposed[index].hops) + ",\"active\":" + idListJson(ids) + "}";
    }
    return ok(json + "]}");
}

HttpResponse path(const DashboardState& app, const HttpRequest& request) {
    if (app.network.empty()) {
        return fail(400, "No network map loaded. Place network.txt in the working directory and restart.");
    }
    const std::string from = field(request, "from");
    const std::string to = field(request, "to");
    for (const std::string* device : {&from, &to}) {
        if (!app.network.contains(*device)) {
            return fail(400, "Device " + *device + " is not on the network map.");
        }
    }
    const auto result = app.network.cheapestPath(from, to);
    if (!result) {
        return fail(400, "No path connects " + from + " and " + to + ".");
    }
    std::string json = "{\"cost\":" + std::to_string(result->cost) + ",\"devices\":[";
    for (std::size_t index = 0; index < result->devices.size(); ++index) {
        json += (index ? "," : "") + jsonString(result->devices[index]);
    }
    return ok(json + "]}");
}

HttpResponse compression(const DashboardState& app) {
    const ArchiveReport report = archiveReport(app.desk);
    std::string json = "{\"characters\":" + std::to_string(report.characters) +
                       ",\"distinctSymbols\":" + std::to_string(report.distinctSymbols) +
                       ",\"fixedBits\":" + std::to_string(report.fixedBits) +
                       ",\"huffmanBits\":" + std::to_string(report.huffmanBits) +
                       ",\"roundTrip\":" + (report.roundTrip ? "true" : "false") + ",\"common\":[";
    for (std::size_t index = 0; index < report.commonSymbols.size(); ++index) {
        const auto& symbol = report.commonSymbols[index];
        json += (index ? "," : "") + std::string("{\"symbol\":") + jsonString(std::string(1, symbol.symbol)) +
                ",\"count\":" + std::to_string(symbol.count) + ",\"code\":" + jsonString(symbol.code) + "}";
    }
    return ok(json + "]}");
}

// Sends each request to the matching function above.
HttpResponse route(DashboardState& app, const HttpRequest& request) {
    const bool get = request.method == "GET";
    if (get && (request.path == "/" || request.path == "/index.html")) {
        return {200, "text/html; charset=utf-8", app.page};
    }
    if (get && request.path == "/api/state") return state(app);
    if (get && request.path == "/api/incident") return findIncident(app, request);
    if (get && request.path == "/api/filter") return filterIncidents(app, request);
    if (get && request.path == "/api/blast") return blast(app, request);
    if (get && request.path == "/api/path") return path(app, request);
    if (get && request.path == "/api/compression") return compression(app);
    if (!get && request.path == "/api/add") return addIncident(app, request);
    if (!get && request.path == "/api/status") return changeStatus(app, request);
    if (!get && request.path == "/api/undo") return undoChange(app);
    return fail(404, "Unknown address.");
}

std::string readPage(const std::filesystem::path& file) {
    std::ifstream input(file);
    if (!input) {
        throw std::runtime_error("Could not open the dashboard page " + file.string());
    }
    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

}  // namespace

int main(int argc, char* argv[]) {
    // Usage: incident_dashboard [port]. The default port is 8080.
    int port = 8080;
    if (argc > 2 || (argc == 2 && !(std::istringstream(argv[1]) >> port))) {
        std::cerr << "Usage: " << argv[0] << " [port]\n";
        return 1;
    }
    std::signal(SIGPIPE, SIG_IGN);  // A closed browser tab must not end the program.

    // Names the file being read if loading fails, like the terminal app does.
    std::string source = "dashboard page";
    try {
        // The page lives in dashboard/index.html, beside the build/ folder that holds this program.
        const std::string page =
            readPage(std::filesystem::path(argv[0]).parent_path() / ".." / "dashboard" / "index.html");
        source = dataPath.string();
        IncidentDesk desk = loadIncidents(dataPath);
        source = networkPath.string();
        const NetworkMap network = loadNetwork(networkPath);
        source = "server";
        DashboardState app{desk, network, page};

        WebServer server(port);
        const std::string url = "http://127.0.0.1:" + std::to_string(server.port()) + "/";
        std::cout << "Cyber Incident Desk dashboard is running at " << url << '\n'
                  << "Loaded " << app.desk.summary().total() << " incidents and "
                  << app.network.deviceCount() << " network devices. Press Ctrl+C to stop." << std::endl;
#ifdef __APPLE__
        if (isatty(STDOUT_FILENO)) {
            std::system(("open " + url).c_str());  // Open the page in the default browser.
        }
#endif
        server.serveForever([&app](const HttpRequest& request) { return route(app, request); });
    } catch (const std::exception& error) {
        std::cerr << "Cyber Incident Desk dashboard error (" << source << "): " << error.what() << '\n';
        return 1;
    }
}
