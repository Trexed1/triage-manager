#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <functional>
#include <map>
#include <string>

// A deliberately small HTTP server for the local dashboard. It knows nothing about incidents.
// It listens only on 127.0.0.1 (this computer) and handles one request at a time, so the
// dashboard's data never needs locks.

struct HttpRequest {
    std::string method;                         // "GET" or "POST"
    std::string path;                           // For example "/api/state"
    std::map<std::string, std::string> params;  // Decoded query-string and form fields
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "application/json; charset=utf-8";
    std::string body;
};

using RequestHandler = std::function<HttpResponse(const HttpRequest&)>;

class WebServer {
public:
    // Opens the listening socket. Port 0 lets the operating system choose a free port.
    // Throws std::system_error if the port cannot be used.
    explicit WebServer(int port);
    ~WebServer();
    WebServer(const WebServer&) = delete;
    WebServer& operator=(const WebServer&) = delete;

    int port() const { return port_; }
    // Accepts and answers requests until the program is stopped (Ctrl+C).
    void serveForever(const RequestHandler& handler);

private:
    int listener_ = -1;
    int port_ = 0;

    void handleClient(int client, const RequestHandler& handler) const;
};

// Turns "a+b%21" into "a b!". Exposed for clarity; the server applies it to every field.
std::string urlDecode(const std::string& text);

#endif
