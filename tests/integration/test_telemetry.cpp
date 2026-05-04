#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <iostream>
#include <vector>
#include <thread>
#include "../../src/infra/telemetry/TelemetryServer.hpp"

// Teste simples de conexão IPC
bool test_socket_connection() {
    TelemetryServer server("/tmp/test.sock");
    server.start();
    
    // Pequeno delay para o server abrir
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    int client_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un addr;
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/tmp/test.sock");

    bool connected = (connect(client_fd, (struct sockaddr*)&addr, sizeof(addr)) == 0);
    close(client_fd);
    
    return connected;
}

int main() {
    if (test_socket_connection()) {
        std::cout << "TDD Telemetry: Teste de conexão passou!" << std::endl;
        return 0;
    } else {
        std::cerr << "TDD Telemetry: Falha na conexão!" << std::endl;
        return 1;
    }
}
