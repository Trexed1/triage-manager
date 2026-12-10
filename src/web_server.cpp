#include "web_server.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <string>
#include <system_error>

namespace {

constexpr std::size_t maxHeaderBytes = 16 * 1024;
constexpr std::size_t maxBodyBytes = 64 * 1024;

const char* reasonPhrase(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        default: return "Internal Server Error";
    }
}

std::string lowercase(std::string text) {
    for (char& letter : text) {
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
    return text;
}

// Splits "a=1&b=two" into fields and decodes each name and value.
void parseFields(const std::string& text, std::map<std::string, std::string>& fields) {
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t end = text.find('&', start);
        if (end == std::string::npos) {
            end = text.size();
        }
        const std::string pair = text.substr(start, end - start);
        if (!pair.empty()) {
            const std::size_t equals = pair.find('=');
            if (equals == std::string::npos) {
                fields[urlDecode(pair)] = "";
            } else {
                fields[urlDecode(pair.substr(0, equals))] = urlDecode(pair.substr(equals + 1));
            }
        }
        start = end + 1;
    }
}

void sendAll(int client, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
        const ssize_t result = send(client, data.data() + sent, data.size() - sent, 0);
        if (result <= 0) {
            return;  // The browser went away. Nothing useful can be done.
        }
        sent += static_cast<std::size_t>(result);
    }
}

void sendResponse(int client, const HttpResponse& response) {
    std::string head = "HTTP/1.1 " + std::to_string(response.status) + " " + reasonPhrase(response.status) +
                       "\r\nContent-Type: " + response.contentType +
                       "\r\nContent-Length: " + std::to_string(response.body.size()) +
                       "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
    sendAll(client, head + response.body);
}

HttpResponse errorResponse(int status, const std::string& message) {
    return {status, "application/json; charset=utf-8", "{\"error\":\"" + message + "\"}"};
}

}  // namespace

std::string urlDecode(const std::string& text) {
    std::string decoded;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] == '+') {
            decoded += ' ';
        } else if (text[index] == '%' && index + 2 < text.size() &&
                   std::isxdigit(static_cast<unsigned char>(text[index + 1])) &&
                   std::isxdigit(static_cast<unsigned char>(text[index + 2]))) {
            decoded += static_cast<char>(std::strtol(text.substr(index + 1, 2).c_str(), nullptr, 16));
            index += 2;
        } else {
            decoded += text[index];
        }
    }
    return decoded;
}

WebServer::WebServer(int port) {
    listener_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listener_ < 0) {
        throw std::system_error(errno, std::generic_category(), "Could not create a socket");
    }
    const int reuse = 1;
    setsockopt(listener_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<unsigned short>(port));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // 127.0.0.1 only: other computers cannot connect.
    if (bind(listener_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0 ||
        listen(listener_, 16) < 0) {
        const int error = errno;
        close(listener_);
        throw std::system_error(error, std::generic_category(), "Could not use port " + std::to_string(port));
    }
    socklen_t length = sizeof(address);
    getsockname(listener_, reinterpret_cast<sockaddr*>(&address), &length);
    port_ = ntohs(address.sin_port);
}

WebServer::~WebServer() {
    if (listener_ >= 0) {
        close(listener_);
    }
}

void WebServer::serveForever(const RequestHandler& handler) {
    while (true) {
        const int client = accept(listener_, nullptr, nullptr);
        if (client < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw std::system_error(errno, std::generic_category(), "Could not accept a connection");
        }
        // A browser may open a connection and send nothing. Give up on it after two seconds.
        timeval timeout{2, 0};
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        handleClient(client, handler);
        close(client);
    }
}

void WebServer::handleClient(int client, const RequestHandler& handler) const {
    // 1. Read until the blank line that ends the headers.
    std::string data;
    char buffer[4096];
    std::size_t headerEnd;
    while ((headerEnd = data.find("\r\n\r\n")) == std::string::npos) {
        if (data.size() > maxHeaderBytes) {
            sendResponse(client, errorResponse(413, "Request headers are too large."));
            return;
        }
        const ssize_t received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            return;
        }
        data.append(buffer, static_cast<std::size_t>(received));
    }

    // 2. Request line, for example "POST /api/add HTTP/1.1".
    HttpRequest request;
    const std::size_t lineEnd = data.find("\r\n");
    const std::string requestLine = data.substr(0, lineEnd);
    const std::size_t firstSpace = requestLine.find(' ');
    const std::size_t secondSpace = requestLine.find(' ', firstSpace + 1);
    if (firstSpace == std::string::npos || secondSpace == std::string::npos) {
        sendResponse(client, errorResponse(400, "Malformed request."));
        return;
    }
    request.method = requestLine.substr(0, firstSpace);
    const std::string target = requestLine.substr(firstSpace + 1, secondSpace - firstSpace - 1);
    const std::size_t question = target.find('?');
    request.path = target.substr(0, question);
    if (question != std::string::npos) {
        parseFields(target.substr(question + 1), request.params);
    }

    // 3. Headers. Names are case-insensitive, so compare them in lowercase.
    std::map<std::string, std::string> headers;
    std::size_t position = lineEnd + 2;
    while (position < headerEnd) {
        const std::size_t end = data.find("\r\n", position);
        const std::string line = data.substr(position, end - position);
        const std::size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string value = line.substr(colon + 1);
            value.erase(0, value.find_first_not_of(' '));
            headers[lowercase(line.substr(0, colon))] = value;
        }
        position = end + 2;
    }

    // 4. Safety checks for a server on this computer:
    //    - The Host header must name this server. That blocks web pages that trick the browser
    //      into treating another site name as 127.0.0.1 (DNS rebinding).
    //    - Changes need an X-Dashboard header. Browsers will not let other websites add custom
    //      headers to requests sent here, so only our own page can change incidents.
    const std::string portText = std::to_string(port_);
    const std::string host = headers["host"];
    if (host != "127.0.0.1:" + portText && host != "localhost:" + portText) {
        sendResponse(client, errorResponse(403, "Unexpected Host header."));
        return;
    }
    if (request.method == "POST" && headers["x-dashboard"] != "1") {
        sendResponse(client, errorResponse(403, "Changes must come from the dashboard page."));
        return;
    }
    if (request.method != "GET" && request.method != "POST") {
        sendResponse(client, errorResponse(405, "Only GET and POST are supported."));
        return;
    }

    // 5. Body (form fields) for POST requests.
    std::size_t bodyLength = 0;
    if (headers.count("content-length")) {
        bodyLength = static_cast<std::size_t>(std::strtoul(headers["content-length"].c_str(), nullptr, 10));
    }
    if (bodyLength > maxBodyBytes) {
        sendResponse(client, errorResponse(413, "Request body is too large."));
        return;
    }
    std::string body = data.substr(headerEnd + 4);
    while (body.size() < bodyLength) {
        const ssize_t received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            return;
        }
        body.append(buffer, static_cast<std::size_t>(received));
    }
    parseFields(body.substr(0, bodyLength), request.params);

    // A bug in one request should not stop the whole dashboard.
    HttpResponse response;
    try {
        response = handler(request);
    } catch (const std::exception&) {
        response = errorResponse(500, "The dashboard hit an internal error.");
    }
    sendResponse(client, response);
}
