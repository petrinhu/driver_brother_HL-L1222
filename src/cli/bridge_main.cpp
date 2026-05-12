// brhll1222-bridge: standalone binary que expõe a impressora via HTTP
// usando o `HttpToUsbBridge`. Default port 9100, bind 127.0.0.1.
// Print handler default executa `lp -d brhll1222` com body via stdin.
// Status handler default consulta `lpstat -p brhll1222`.
//
// Uso:
//   brhll1222-bridge [--port N] [--bind 0.0.0.0] [--queue brhll1222]
//
// Endpoints HTTP:
//   GET  /health   -> 200 ok
//   GET  /status   -> 200 application/json
//   POST /print    -> 200 application/json {"job":"<id>"}

#include "../infra/http/HttpToUsbBridge.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

HttpToUsbBridge* g_bridge = nullptr;

void sigint_handler(int /*sig*/) {
    if (g_bridge != nullptr) {
        g_bridge->stop();
    }
}

std::string run_command_collect(const std::string& cmd) {
    std::array<char, 4096> buf{};
    std::string out;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(::popen(cmd.c_str(), "r"),
                                                  ::pclose);
    if (!pipe) {
        return "";
    }
    while (std::fgets(buf.data(), buf.size(), pipe.get()) != nullptr) {
        out.append(buf.data());
    }
    return out;
}

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char esc[8];
                    std::snprintf(esc, sizeof(esc), "\\u%04x",
                                  static_cast<unsigned char>(c));
                    out += esc;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::uint16_t port = 9100;
    std::string bind_addr = "127.0.0.1";
    std::string queue = "brhll1222";

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--bind" && i + 1 < argc) {
            bind_addr = argv[++i];
        } else if (arg == "--queue" && i + 1 < argc) {
            queue = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0]
                      << " [--port N] [--bind 0.0.0.0] [--queue NAME]\n";
            return 0;
        } else {
            std::cerr << "unknown arg: " << arg << "\n";
            return 2;
        }
    }

    HttpToUsbBridge bridge(port, bind_addr);
    g_bridge = &bridge;
    std::signal(SIGINT, sigint_handler);
    std::signal(SIGTERM, sigint_handler);

    // Print handler: pipe body para `lp -d QUEUE -` (stdin).
    bridge.set_print_handler([&queue](const std::vector<std::uint8_t>& body) {
        const std::string cmd = "lp -d " + queue + " - 2>&1";
        FILE* p = ::popen(cmd.c_str(), "w");
        if (p == nullptr) {
            return std::string{R"({"error":"popen failed"})"};
        }
        const auto written = std::fwrite(body.data(), 1, body.size(), p);
        const int rc = ::pclose(p);
        std::ostringstream oss;
        oss << "{\"bytes_sent\":" << written
            << ",\"exit_code\":" << rc
            << ",\"queue\":\"" << queue << "\"}";
        return oss.str();
    });

    // Status handler: lpstat -p QUEUE em JSON.
    bridge.set_status_handler([&queue]() {
        const std::string out = run_command_collect("lpstat -p " + queue
                                                    + " 2>&1");
        return std::string{"{\"queue\":\"" + queue
                           + "\",\"lpstat\":\"" + json_escape(out) + "\"}"};
    });

    if (!bridge.start()) {
        std::cerr << "ERROR: bridge.start() failed (port " << port
                  << " bind " << bind_addr << ")\n";
        return 1;
    }
    std::cout << "brhll1222-bridge listening on " << bind_addr
              << ":" << bridge.bound_port()
              << " (queue=" << queue << ")\n" << std::flush;
    bridge.run_forever();
    return 0;
}
