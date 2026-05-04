#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <iostream>
#include <thread>
#include <cstring>
#include "../../src/infra/telemetry/TelemetryServer.hpp"

// TDD RED: O servidor deve enviar uma mensagem específica
bool test_broadcast_message() {
    TelemetryServer server("/tmp/test_msg.sock");
    server.start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    int client_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un addr;
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/tmp/test_msg.sock");

    if (connect(client_fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) return false;

    server.broadcast("PING");
    
    char buffer[1024];
    ssize_t bytes = read(client_fd, buffer, sizeof(buffer));
    close(client_fd);
    
    return (bytes > 0 && std::string(buffer, bytes) == "PING");
}

int main() {
    if (test_broadcast_message()) {
        std::cout << "TDD Telemetry: Teste de broadcast passou!" << std::endl;
        return 0;
    } else {
        std::cerr << "TDD Telemetry: Falha na mensagem!" << std::endl;
        return 1;
    }
}
