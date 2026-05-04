#include "TelemetryServer.hpp"
#include <iostream>
#include <vector>

#include "TelemetryServer.hpp"
#include <iostream>
#include <vector>
#include <cstring>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

TelemetryServer::TelemetryServer(const std::string& socket_path) 
    : path_(socket_path), server_fd_(-1), running_(false), last_client_(-1) {
    
    server_fd_ = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd_ == -1) return;

    sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path_.c_str(), sizeof(addr.sun_path)-1);
    
    unlink(path_.c_str());
    if (bind(server_fd_, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        close(server_fd_);
        server_fd_ = -1;
        return;
    }
    
    listen(server_fd_, 5);

    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    setsockopt(server_fd_, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
}

TelemetryServer::~TelemetryServer() {
    running_ = false;
    if(last_client_ != -1) close(last_client_);
    if(server_fd_ != -1) close(server_fd_);
    unlink(path_.c_str());
}

void TelemetryServer::start() {
    if (server_fd_ == -1) return;
    running_ = true;
    std::thread([this]() {
        while(running_) {
            int client_fd = accept(server_fd_, nullptr, nullptr);
            if(client_fd != -1) {
                if (last_client_ != -1) close(last_client_);
                last_client_ = client_fd;
            }
        }
    }).detach();
}

void TelemetryServer::broadcast(const std::string& message) {
    if (last_client_ != -1) {
        send(last_client_, message.c_str(), message.size(), 0);
    }
}
