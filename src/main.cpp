#include "daemon/PrintDaemon.hpp"
#include "infra/config/Config.hpp"
#include "infra/encoders/BrotherBlockEncoder.hpp"
#include "infra/logging/StructuredLogger.hpp"
#include "infra/telemetry/TelemetryServer.hpp"

#include <cstdlib>
#include <memory>
#include <string>

int main() {
    // Default: A4 mono 600dpi -> 4960 px largura -> 620 bytes/linha.
    // PPD/CUPS ajusta via env BR_LINE_BYTES.
    constexpr std::size_t DEFAULT_LINE_BYTES = 620;
    std::size_t line_bytes = DEFAULT_LINE_BYTES;
    if (const char* env = std::getenv("BR_LINE_BYTES"); env != nullptr) {
        try {
            const auto parsed = std::stoul(env);
            if (parsed > 0) {
                line_bytes = parsed;
            }
        } catch (...) {
            // mantém default
        }
    }

    std::string job_name = "DRV_JOB";
    if (const char* env = std::getenv("BR_JOB_NAME"); env != nullptr) {
        job_name = env;
    }

    auto encoder = std::make_unique<BrotherBlockEncoder>(line_bytes, job_name);
    auto telemetry = std::make_unique<TelemetryServer>(Config::telemetry_socket_path());
    auto logger = std::make_unique<StructuredLogger>(Config::saude_log_path(),
                                                     Config::errors_log_path());
    PrintDaemon daemon(std::move(encoder), std::move(telemetry), std::move(logger));
    daemon.run();
    return 0;
}
