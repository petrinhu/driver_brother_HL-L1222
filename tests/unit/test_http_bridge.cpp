// Tests do HttpToUsbBridge. Sobe bridge em port 0 (kernel atribui port
// livre), conecta como cliente local na mesma thread, valida responses.

#include "../../src/infra/http/HttpToUsbBridge.hpp"

#include <gtest/gtest.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace {

struct ClientResponse {
    int status_code = 0;
    std::string body;
};

ClientResponse do_http(std::uint16_t port, const std::string& request) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return {};
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    ::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        ::close(fd);
        return {};
    }
    ::send(fd, request.data(), request.size(), 0);

    std::string raw;
    char buf[4096];
    while (true) {
        const auto rc = ::recv(fd, buf, sizeof(buf), 0);
        if (rc <= 0) break;
        raw.append(buf, rc);
    }
    ::close(fd);

    ClientResponse r;
    // parse "HTTP/1.1 NNN ..."
    if (raw.size() < 12) return r;
    r.status_code = std::stoi(raw.substr(9, 3));
    const auto body_pos = raw.find("\r\n\r\n");
    if (body_pos != std::string::npos) {
        r.body = raw.substr(body_pos + 4);
    }
    return r;
}

// Helper: roda bridge em thread separada, processa 1 request, junta thread.
class BridgeFixture : public ::testing::Test {
protected:
    HttpToUsbBridge bridge{0, "127.0.0.1"};

    void serve_one(std::function<void()> action_during_serve) {
        ASSERT_TRUE(bridge.start());
        std::thread serve([&]() {
            (void)bridge.run_once(1);
        });
        // Pequeno yield para garantir bridge esteja em accept().
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        action_during_serve();
        serve.join();
    }
};

}  // namespace

TEST_F(BridgeFixture, GetHealthReturns200Ok) {
    serve_one([&]() {
        const auto r = do_http(bridge.bound_port(),
                               "GET /health HTTP/1.1\r\n"
                               "Host: localhost\r\n"
                               "Connection: close\r\n\r\n");
        EXPECT_EQ(r.status_code, 200);
        EXPECT_EQ(r.body, "ok\n");
    });
}

TEST_F(BridgeFixture, GetStatusUsesProvidedHandler) {
    bridge.set_status_handler([]() {
        return std::string{R"({"code":10001,"online":true})"};
    });
    serve_one([&]() {
        const auto r = do_http(bridge.bound_port(),
                               "GET /status HTTP/1.1\r\n"
                               "Host: localhost\r\n\r\n");
        EXPECT_EQ(r.status_code, 200);
        EXPECT_NE(r.body.find("\"code\":10001"), std::string::npos);
        EXPECT_NE(r.body.find("\"online\":true"), std::string::npos);
    });
}

TEST_F(BridgeFixture, GetStatusFallbackWhenNoHandler) {
    serve_one([&]() {
        const auto r = do_http(bridge.bound_port(),
                               "GET /status HTTP/1.1\r\n"
                               "Host: localhost\r\n\r\n");
        EXPECT_EQ(r.status_code, 200);
        EXPECT_NE(r.body.find("unknown"), std::string::npos);
    });
}

TEST_F(BridgeFixture, PostPrintInvokesHandlerWithBody) {
    std::vector<std::uint8_t> received;
    bridge.set_print_handler([&](const std::vector<std::uint8_t>& payload) {
        received = payload;
        return std::string{R"({"job":"42"})"};
    });
    serve_one([&]() {
        const std::string body = "HELLO BROTHER";
        std::string req = "POST /print HTTP/1.1\r\n"
                          "Host: localhost\r\n"
                          "Content-Type: application/octet-stream\r\n"
                          "Content-Length: " + std::to_string(body.size()) +
                          "\r\n\r\n" + body;
        const auto r = do_http(bridge.bound_port(), req);
        EXPECT_EQ(r.status_code, 200);
        EXPECT_NE(r.body.find("\"job\":\"42\""), std::string::npos);
    });
    EXPECT_EQ(std::string(received.begin(), received.end()), "HELLO BROTHER");
}

TEST_F(BridgeFixture, PostPrintWithoutHandlerReturns503) {
    serve_one([&]() {
        std::string req = "POST /print HTTP/1.1\r\n"
                          "Host: localhost\r\n"
                          "Content-Length: 5\r\n\r\nHELLO";
        const auto r = do_http(bridge.bound_port(), req);
        EXPECT_EQ(r.status_code, 503);
    });
}

TEST_F(BridgeFixture, UnknownRouteReturns404) {
    serve_one([&]() {
        const auto r = do_http(bridge.bound_port(),
                               "GET /nonsense HTTP/1.1\r\n"
                               "Host: localhost\r\n\r\n");
        EXPECT_EQ(r.status_code, 404);
    });
}

TEST_F(BridgeFixture, MalformedRequestReturns400) {
    serve_one([&]() {
        // Request line sem espaços = malformado
        const auto r = do_http(bridge.bound_port(), "BAD\r\n\r\n");
        EXPECT_EQ(r.status_code, 400);
    });
}

TEST_F(BridgeFixture, BoundPortIsNonZeroAfterStart) {
    ASSERT_TRUE(bridge.start());
    EXPECT_GT(bridge.bound_port(), 0);
}

TEST(HttpToUsbBridgeStandalone, StartFailsOnAlreadyBoundPort) {
    HttpToUsbBridge first{0, "127.0.0.1"};
    ASSERT_TRUE(first.start());
    HttpToUsbBridge second{first.bound_port(), "127.0.0.1"};
    EXPECT_FALSE(second.start());
}
