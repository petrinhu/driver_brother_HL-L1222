#include "TelemetryServer.hpp"

#include <cstring>
#include <string>
#include <thread>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>

struct TelemetryServer::Impl {
    std::string path;
    int server_fd{-1};
    int last_client{-1};
    bool running{false};

    explicit Impl(const std::string& socket_path) : path(socket_path) {
        server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
        if (server_fd == -1) {
            return;
        }

        sockaddr_un addr{};
        addr.sun_family = AF_UNIX;
        std::strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);

        unlink(path.c_str());
        if (bind(server_fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1) {
            close(server_fd);
            server_fd = -1;
            return;
        }

        listen(server_fd, 5);

        timeval tv{};
        tv.tv_sec = 1;
        setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    }

    ~Impl() noexcept {
        running = false;
        if (last_client != -1) {
            close(last_client);
        }
        if (server_fd != -1) {
            close(server_fd);
        }
        unlink(path.c_str());
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) = delete;
    Impl& operator=(Impl&&) = delete;
};

TelemetryServer::TelemetryServer(const std::string& socket_path)
    : impl_(std::make_unique<Impl>(socket_path)) {}

TelemetryServer::~TelemetryServer() noexcept = default;

void TelemetryServer::start() {
    if (impl_->server_fd == -1) {
        return;
    }
    impl_->running = true;
    Impl* p = impl_.get();
    std::thread([p]() {
        while (p->running) {
            int client_fd = accept(p->server_fd, nullptr, nullptr);
            if (client_fd != -1) {
                if (p->last_client != -1) {
                    close(p->last_client);
                }
                p->last_client = client_fd;
            }
        }
    }).detach();
}

void TelemetryServer::broadcast(const std::string& message) const {
    if (impl_->last_client != -1) {
        send(impl_->last_client, message.c_str(), message.size(), 0);
    }
}

bool TelemetryServer::is_running() const {
    return impl_->running;
}
