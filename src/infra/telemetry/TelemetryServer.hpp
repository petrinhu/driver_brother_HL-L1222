#ifndef TELEMETRY_SERVER_HPP
#define TELEMETRY_SERVER_HPP

#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <thread>

class TelemetryServer {
public:
    TelemetryServer(const std::string& socket_path);
    ~TelemetryServer();
    void start();
    void broadcast(const std::string& message);

private:
    std::string path_;
    int server_fd_;
    int last_client_;
    bool running_;
};

#endif
