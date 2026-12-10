// Starts the real dashboard program in temporary folders and checks every route over HTTP.
// Usage, from the project root: ./build/dashboard_tests ./build/incident_dashboard

#include "test_support.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>

#include <cctype>
#include <cstdio>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace testkit;

namespace {

fs::path program;   // Absolute path of the dashboard under test
fs::path examples;  // The project's examples folder

using Fields = std::vector<std::pair<std::string, std::string>>;

struct Reply {
    int status;
    std::string body;
};

// Encodes form fields the way a browser does: letters, digits, and -_.~ stay, everything else is %XX.
std::string formEncode(const Fields& fields) {
    std::string text;
    for (const auto& [name, value] : fields) {
        text += (text.empty() ? "" : "&") + name + "=";
        for (const unsigned char c : value) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                text += static_cast<char>(c);
            } else {
                char hex[4];
                std::snprintf(hex, sizeof hex, "%%%02X", c);
                text += hex;
            }
        }
    }
    return text;
}

// Runs the dashboard on a port the operating system chooses and sends it HTTP requests.
class Dashboard {
public:
    explicit Dashboard(const fs::path& folder) {
        process_ = startProgram({program.string(), "0"}, folder, "/dev/null", false);
        std::string line;
        char c = '\0';
        while (read(process_.out, &c, 1) == 1 && c != '\n') {
            line += c;
        }
        const std::string marker = "dashboard is running at http://127.0.0.1:";
        if (!contains(line, marker)) {
            const RunResult failed = finishProgram(process_);
            throw std::runtime_error("Dashboard did not start: " + line + failed.err);
        }
        port_ = std::stoi(line.substr(line.find(marker) + marker.size()));
    }

    ~Dashboard() {
        kill(process_.pid, SIGTERM);
        finishProgram(process_);  // Reads what is left and waits for the program to exit
    }

    Dashboard(const Dashboard&) = delete;
    Dashboard& operator=(const Dashboard&) = delete;

    // POST requests get the X-Dashboard header the page sends. Entries in extra replace defaults.
    Reply request(const std::string& method, const std::string& path, const Fields* fields = nullptr,
                  const Fields& extra = {}) const {
        const std::string body = fields != nullptr ? formEncode(*fields) : "";
        Fields headers = {{"Host", "127.0.0.1:" + std::to_string(port_)}, {"Connection", "close"}};
        if (method == "POST") {
            headers.push_back({"X-Dashboard", "1"});
        }
        if (fields != nullptr) {
            headers.push_back({"Content-Type", "application/x-www-form-urlencoded"});
            headers.push_back({"Content-Length", std::to_string(body.size())});
        }
        for (const auto& [name, value] : extra) {
            for (auto& header : headers) {
                if (header.first == name) {
                    header.second = value;
                }
            }
        }
        std::string message = method + " " + path + " HTTP/1.1\r\n";
        for (const auto& [name, value] : headers) {
            message += name + ": " + value + "\r\n";
        }
        message += "\r\n" + body;
        return exchange(message);
    }

    Reply get(const std::string& path) const { return request("GET", path); }

    Reply post(const std::string& path, const Fields& fields) const { return request("POST", path, &fields); }

private:
    // Sends one request on a new connection and reads until the server closes it.
    Reply exchange(const std::string& message) const {
        const int connection = socket(AF_INET, SOCK_STREAM, 0);
        expect(connection >= 0, "Could not create a socket");
        timeval timeout{5, 0};
        setsockopt(connection, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<uint16_t>(port_));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(connection, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0) {
            close(connection);
            throw std::runtime_error("Could not connect to the dashboard");
        }
        for (std::size_t sent = 0; sent < message.size();) {
            const ssize_t wrote = send(connection, message.data() + sent, message.size() - sent, 0);
            if (wrote <= 0) {
                break;
            }
            sent += static_cast<std::size_t>(wrote);
        }
        std::string response;
        char buffer[4096];
        for (ssize_t got; (got = recv(connection, buffer, sizeof buffer, 0)) > 0;) {
            response.append(buffer, static_cast<std::size_t>(got));
        }
        close(connection);
        const std::size_t split = response.find("\r\n\r\n");
        expect(startsWith(response, "HTTP/1.1 ") && split != std::string::npos, "Bad HTTP response: " + response);
        return {std::stoi(response.substr(9, 3)), response.substr(split + 4)};
    }

    Process process_{};
    int port_ = 0;
};

// The text of the JSON array that follows "key":[ ... ], brackets included. Skips text inside strings.
std::string jsonArray(const std::string& json, const std::string& key) {
    const std::size_t start = json.find("\"" + key + "\":[");
    expect(start != std::string::npos, "No array " + key + " in " + json);
    const std::size_t open = json.find('[', start);
    int depth = 0;
    bool inString = false;
    for (std::size_t i = open; i < json.size(); ++i) {
        const char c = json[i];
        if (inString) {
            if (c == '\\') {
                ++i;
            } else if (c == '"') {
                inString = false;
            }
        } else if (c == '"') {
            inString = true;
        } else if (c == '[' || c == '{') {
            ++depth;
        } else if ((c == ']' || c == '}') && --depth == 0) {
            return json.substr(open, i - open + 1);
        }
    }
    throw std::runtime_error("Unclosed array " + key);
}

// Every number that follows "key": in text, in order.
std::vector<long> numbersAfter(const std::string& text, const std::string& key) {
    std::vector<long> numbers;
    const std::string marker = "\"" + key + "\":";
    for (std::size_t at = text.find(marker); at != std::string::npos; at = text.find(marker, at + 1)) {
        numbers.push_back(std::stol(text.substr(at + marker.size())));
    }
    return numbers;
}

long jsonNumber(const std::string& json, const std::string& key) {
    const std::vector<long> numbers = numbersAfter(json, key);
    expect(!numbers.empty(), "No number " + key + " in " + json);
    return numbers.front();
}

// IDs of the incident objects in an array such as "active" or "incidents".
std::vector<long> incidentIds(const std::string& json, const std::string& key) {
    return numbersAfter(jsonArray(json, key), "id");
}

void checkDashboard(const fs::path& folder) {
    fs::copy_file(examples / "network.txt", folder / "network.txt");
    {
        const Dashboard app(folder);
        Reply reply = app.get("/");
        expect(reply.status == 200 && contains(reply.body, "<title>Cyber Incident Desk</title>"), "Page not served");

        reply = app.get("/api/state");
        expect(reply.status == 200 && jsonNumber(reply.body, "total") == 0 && contains(reply.body, "\"active\":[]"),
               reply.body);
        expect(contains(reply.body, "\"network\":[\"core-switch\",\"dc-01\",\"file-srv\","), reply.body);

        const std::vector<std::vector<std::string>> reports = {
            {"Suspicious email", "mailbox-test", "3"}, {"Outdated software", "ws-22", "4"},
            {"Suspected ransomware", "ws-07", "1"}, {"Failed admin logins", "server-test", "2"},
            {"Unusual admin session", "ws-15", "2"},
        };
        long number = 1;
        for (const auto& report : reports) {
            reply = app.post("/api/add", {{"title", report[0]}, {"device", report[1]}, {"severity", report[2]},
                                          {"description", "Fictional note"}});
            expect(reply.status == 200 && jsonNumber(reply.body, "id") == number && contains(reply.body, "\"saved\":true"),
                   reply.body);
            ++number;
        }

        reply = app.get("/api/state");
        expect(incidentIds(reply.body, "active") == std::vector<long>{3, 4, 5, 1, 2}, "Linked-list order");
        expect(jsonNumber(reply.body, "total") == 5 && jsonNumber(reply.body, "buckets") == 17, reply.body);
        expect(contains(jsonArray(reply.body, "devices"),
                        "[{\"device\":\"mailbox-test\",\"ids\":[1]},{\"device\":\"server-test\",\"ids\":[4]},"
                        "{\"device\":\"ws-07\",\"ids\":[3]},{\"device\":\"ws-15\",\"ids\":[5]},"
                        "{\"device\":\"ws-22\",\"ids\":[2]}]") &&
                   jsonNumber(reply.body, "deviceTreeHeight") == 3,
               reply.body);

        reply = app.get("/api/incident?id=4");
        expect(reply.status == 200 && contains(reply.body, "\"title\":\"Failed admin logins\""), reply.body);
        reply = app.get("/api/incident?id=42");
        expect(reply.status == 404 && reply.body == "{\"error\":\"Incident #42 was not found.\"}", reply.body);

        expect(app.post("/api/status", {{"id", "4"}, {"status", "2"}}).status == 200, "Start #4");
        expect(app.post("/api/status", {{"id", "4"}, {"status", "3"}}).status == 200, "Resolve #4");
        expect(incidentIds(app.get("/api/state").body, "active") == std::vector<long>{3, 5, 1, 2}, "Resolved leaves list");
        reply = app.post("/api/status", {{"id", "4"}, {"status", "3"}});
        expect(reply.status == 400 && reply.body == "{\"error\":\"Incident #4 is already Resolved.\"}", reply.body);
        reply = app.post("/api/undo", {});
        expect(reply.status == 200 && contains(reply.body, "\"status\":\"In Progress\""), reply.body);
        expect(incidentIds(app.get("/api/state").body, "active") == std::vector<long>{3, 4, 5, 1, 2},
               "Undo restores list position");

        expect(app.post("/api/status", {{"id", "2"}, {"status", "3"}}).status == 200, "Resolve #2");
        reply = app.get("/api/filter?severity=0&status=3");
        expect(incidentIds(reply.body, "incidents") == std::vector<long>{2}, reply.body);
        reply = app.get("/api/filter?severity=2&status=0");
        expect(incidentIds(reply.body, "incidents") == std::vector<long>{4, 5}, reply.body);

        reply = app.get("/api/blast?id=3&hops=2");
        expect(reply.status == 200 && contains(reply.body, "\"from\":\"ws-07\""), reply.body);
        for (const char* reached : {"{\"device\":\"ws-07\",\"hops\":0,\"active\":[3]}",
                                    "{\"device\":\"core-switch\",\"hops\":1,\"active\":[]}",
                                    "{\"device\":\"ws-15\",\"hops\":2,\"active\":[5]}",
                                    "{\"device\":\"server-test\",\"hops\":2,\"active\":[4]}",
                                    "{\"device\":\"ws-22\",\"hops\":2,\"active\":[]}"}) {  // Resolved #2 is not active
            expect(contains(reply.body, reached), std::string(reached) + " missing from " + reply.body);
        }

        reply = app.get("/api/path?from=ws-07&to=dc-01");
        expect(reply.status == 200 &&
                   reply.body == "{\"cost\":6,\"devices\":[\"ws-07\",\"core-switch\",\"server-test\",\"dc-01\"]}",
               reply.body);
        expect(app.get("/api/path?from=ws-07&to=dc-99").status == 400, "Unknown device");
        expect(app.get("/api/blast?id=1&hops=9").status == 400, "Invalid hop count");

        // Invalid input and the safety checks.
        reply = app.post("/api/add", {{"title", " "}, {"device", "ws-01"}, {"severity", "2"}, {"description", "x"}});
        expect(reply.status == 400 && contains(reply.body, "required"), reply.body);
        const Fields none;
        expect(app.request("POST", "/api/undo", &none, {{"X-Dashboard", "0"}}).status == 403,
               "A change without the dashboard header must be refused");
        expect(app.request("GET", "/api/state", nullptr, {{"Host", "evil.example:80"}}).status == 403,
               "Requests for another host name must be refused");
        expect(app.get("/missing").status == 404, "Unknown path");
        expect(app.request("DELETE", "/api/state").status == 405, "Unknown method");

        // Chapter 11: duplicate warning (LCS) and archive compression (Huffman).
        reply = app.post("/api/add", {{"title", "Failed admin login attempts"}, {"device", "server-test"},
                                      {"severity", "3"}, {"description", "Follow-up"}});
        expect(reply.status == 200 &&
                   contains(reply.body, "\"similar\":[{\"id\":4,\"title\":\"Failed admin logins\",\"percent\":83}]"),
               reply.body);
        reply = app.get("/api/compression");
        expect(reply.status == 200 && contains(reply.body, "\"roundTrip\":true") &&
                   jsonNumber(reply.body, "huffmanBits") < jsonNumber(reply.body, "fixedBits"),
               reply.body);
        expect(jsonNumber(reply.body, "fixedBits") == 8 * jsonNumber(reply.body, "characters"), reply.body);
        const std::vector<long> counts = numbersAfter(jsonArray(reply.body, "common"), "count");
        expect(counts.size() == 5, reply.body);
        for (std::size_t i = 1; i < counts.size(); ++i) {
            expect(counts[i - 1] >= counts[i], "Most frequent symbols first");
        }

        // Text with quotes, backslashes, and symbols survives the round trip.
        const std::string tricky = "Quote \" slash \\ <b>tag</b> & %";
        reply = app.post("/api/add", {{"title", tricky}, {"device", "ws-99"}, {"severity", "4"}, {"description", tricky}});
        expect(reply.status == 200 && contains(reply.body, "\"title\":\"Quote \\\" slash \\\\ <b>tag</b> & %\""),
               reply.body);
    }

    // Saved after each change: a restart sees the records but has no undo history.
    const std::string saved = readFile(folder / "incidents.txt");
    expect(startsWith(saved, "CYBER_INCIDENT_DESK 1\n7\n"), saved);
    const Dashboard app(folder);
    expect(incidentIds(app.get("/api/state").body, "active") == std::vector<long>{3, 4, 5, 1, 6, 7}, "Restart order");
    const Reply reply = app.post("/api/undo", {});
    expect(reply.status == 400 && reply.body == "{\"error\":\"No status changes to undo.\"}", reply.body);
}

void checkWithoutNetwork(const fs::path& folder) {
    {
        const Dashboard app(folder);
        const Reply reply = app.get("/api/path?from=a&to=b");
        expect(reply.status == 400 && contains(reply.body, "No network map loaded"), reply.body);
        expect(contains(app.get("/api/state").body, "\"network\":[]"), "Network list should be empty");
    }
    writeFile(folder / "network.txt", "CYBER_NETWORK 1\n\"a\" \"a\" 1\n");
    const RunResult result = runProgram({program.string(), "0"}, folder, "");
    expect(result.exitCode == 1 && contains(result.err, "(network.txt)"), result.err);
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " path/to/incident_dashboard\n";
        return 2;
    }
    signal(SIGPIPE, SIG_IGN);  // A closed connection becomes an error code instead of ending the tests
    program = fs::weakly_canonical(fs::absolute(argv[1]));
    examples = projectRoot(program) / "examples";

    const std::vector<std::pair<const char*, void (*)(const fs::path&)>> checks = {
        {"dashboard routes", checkDashboard},
        {"without network", checkWithoutNetwork},
    };
    for (const auto& [name, check] : checks) {
        TempDir folder("incident-dashboard-test-");
        try {
            check(folder.path());
        } catch (const std::exception& error) {
            std::cerr << "Dashboard test failed (" << name << "): " << error.what() << '\n';
            return 1;
        }
    }
    std::cout << checks.size() << " dashboard test groups passed.\n";
    return 0;
}
