#include "HttpToUsbBridge.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>
#include <sstream>
#include <utility>

namespace {

constexpr std::size_t kMaxRequestSize = 256UL * 1024UL * 1024UL;  // 256 MB hard cap
constexpr std::size_t kHeaderReadChunk = 4096;

bool send_all(int fd, const char* data, std::size_t len) {
    std::size_t sent = 0;
    while (sent < len) {
        const auto rc = ::send(fd, data + sent, len - sent, MSG_NOSIGNAL);
        if (rc <= 0) {
            return false;
        }
        sent += static_cast<std::size_t>(rc);
    }
    return true;
}

bool send_response(int fd, int status_code, const std::string& reason,
                   const std::string& content_type,
                   const std::string& body) {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << status_code << " " << reason << "\r\n"
        << "Content-Type: " << content_type << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    const std::string buf = oss.str();
    return send_all(fd, buf.data(), buf.size());
}

struct ParsedRequest {
    std::string method;
    std::string path;
    std::size_t content_length = 0;
    std::vector<std::uint8_t> body;
};

bool parse_request_head(const std::string& head, ParsedRequest& out) {
    // request-line: "METHOD PATH HTTP/1.1\r\n"
    const auto eol = head.find("\r\n");
    if (eol == std::string::npos) {
        return false;
    }
    const std::string line = head.substr(0, eol);
    const auto sp1 = line.find(' ');
    if (sp1 == std::string::npos) {
        return false;
    }
    const auto sp2 = line.find(' ', sp1 + 1);
    if (sp2 == std::string::npos) {
        return false;
    }
    out.method = line.substr(0, sp1);
    out.path = line.substr(sp1 + 1, sp2 - sp1 - 1);
    // headers loop
    std::size_t pos = eol + 2;
    while (pos < head.size()) {
        const auto end = head.find("\r\n", pos);
        if (end == std::string::npos) {
            break;
        }
        if (end == pos) {
            break;  // CRLF CRLF
        }
        const std::string h = head.substr(pos, end - pos);
        const auto colon = h.find(':');
        if (colon != std::string::npos) {
            std::string name = h.substr(0, colon);
            std::transform(name.begin(), name.end(), name.begin(),
                           [](unsigned char c) {
                               return static_cast<char>(std::tolower(c));
                           });
            std::string value = h.substr(colon + 1);
            // trim leading whitespace
            const auto vstart = value.find_first_not_of(" \t");
            if (vstart != std::string::npos) {
                value = value.substr(vstart);
            }
            if (name == "content-length") {
                try {
                    out.content_length = std::stoul(value);
                } catch (...) {
                    return false;
                }
            }
        }
        pos = end + 2;
    }
    return true;
}

}  // namespace

HttpToUsbBridge::HttpToUsbBridge(std::uint16_t port, std::string bind_addr)
    : port_(port), bind_addr_(std::move(bind_addr)) {}

HttpToUsbBridge::~HttpToUsbBridge() {
    stop();
    if (server_fd_ >= 0) {
        ::close(server_fd_);
        server_fd_ = -1;
    }
}

void HttpToUsbBridge::set_print_handler(PrintHandler h) {
    print_handler_ = std::move(h);
}

void HttpToUsbBridge::set_status_handler(StatusHandler h) {
    status_handler_ = std::move(h);
}

bool HttpToUsbBridge::start() {
    server_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        return false;
    }
    const int reuse = 1;
    (void)::setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR,
                      &reuse, sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    if (::inet_pton(AF_INET, bind_addr_.c_str(), &addr.sin_addr) != 1) {
        ::close(server_fd_);
        server_fd_ = -1;
        return false;
    }
    if (::bind(server_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        ::close(server_fd_);
        server_fd_ = -1;
        return false;
    }
    if (::listen(server_fd_, 8) != 0) {
        ::close(server_fd_);
        server_fd_ = -1;
        return false;
    }

    // If user bound to port 0, fetch real port assigned by kernel.
    sockaddr_in actual{};
    socklen_t actual_len = sizeof(actual);
    if (::getsockname(server_fd_, reinterpret_cast<sockaddr*>(&actual),
                      &actual_len) == 0) {
        port_ = ntohs(actual.sin_port);
    }

    running_ = true;
    return true;
}

void HttpToUsbBridge::run_forever() {
    while (!stop_requested_.load()) {
        (void)run_once(1);
    }
    running_ = false;
}

int HttpToUsbBridge::run_once(int max_requests) {
    if (server_fd_ < 0) {
        return 0;
    }
    int handled = 0;
    for (int i = 0; i < max_requests && !stop_requested_.load(); ++i) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        const int client_fd = ::accept(server_fd_,
                                       reinterpret_cast<sockaddr*>(&client_addr),
                                       &client_len);
        if (client_fd < 0) {
            return handled;
        }
        (void)handle_client(client_fd);
        ::close(client_fd);
        handled++;
    }
    return handled;
}

void HttpToUsbBridge::stop() {
    stop_requested_ = true;
    // Force accept() to return by shutting down listening socket.
    if (server_fd_ >= 0) {
        ::shutdown(server_fd_, SHUT_RDWR);
    }
}

bool HttpToUsbBridge::handle_client(int client_fd) {
    std::string head;
    head.reserve(kHeaderReadChunk);
    char buf[kHeaderReadChunk];
    std::size_t header_end_pos = std::string::npos;
    while (head.size() < kHeaderReadChunk * 4) {
        const auto rc = ::recv(client_fd, buf, sizeof(buf), 0);
        if (rc <= 0) {
            return false;
        }
        head.append(buf, static_cast<std::size_t>(rc));
        const auto pos = head.find("\r\n\r\n");
        if (pos != std::string::npos) {
            header_end_pos = pos + 4;
            break;
        }
    }
    if (header_end_pos == std::string::npos) {
        return send_response(client_fd, 400, "Bad Request",
                             "text/plain", "header too large\n");
    }

    ParsedRequest req;
    if (!parse_request_head(head.substr(0, header_end_pos), req)) {
        return send_response(client_fd, 400, "Bad Request",
                             "text/plain", "malformed request\n");
    }
    if (req.content_length > kMaxRequestSize) {
        return send_response(client_fd, 413, "Payload Too Large",
                             "text/plain", "body too large\n");
    }
    // Copy already-read body chunk + drain rest from socket.
    if (header_end_pos < head.size()) {
        const auto tail = head.substr(header_end_pos);
        req.body.assign(tail.begin(), tail.end());
    }
    while (req.body.size() < req.content_length) {
        const auto remaining = req.content_length - req.body.size();
        const auto chunk = std::min<std::size_t>(remaining, sizeof(buf));
        const auto rc = ::recv(client_fd, buf, chunk, 0);
        if (rc <= 0) {
            break;
        }
        req.body.insert(req.body.end(), buf, buf + rc);
    }

    if (req.method == "GET" && req.path == "/health") {
        return send_response(client_fd, 200, "OK", "text/plain", "ok\n");
    }
    if (req.method == "GET" && req.path == "/status") {
        const std::string body = status_handler_
            ? status_handler_()
            : std::string{"{\"status\":\"unknown\"}"};
        return send_response(client_fd, 200, "OK", "application/json", body);
    }
    if (req.method == "POST" && req.path == "/print") {
        if (!print_handler_) {
            return send_response(client_fd, 503, "Service Unavailable",
                                 "text/plain", "no print handler\n");
        }
        const std::string job_json = print_handler_(req.body);
        return send_response(client_fd, 200, "OK",
                             "application/json", job_json);
    }
    return send_response(client_fd, 404, "Not Found",
                         "text/plain", "unknown route\n");
}
