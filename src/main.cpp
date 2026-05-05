#include "daemon/PrintDaemon.hpp"
#include "infra/config/Config.hpp"
#include "infra/encoders/BrotherL1222Encoder.hpp"
#include "infra/logging/StructuredLogger.hpp"
#include "infra/telemetry/TelemetryServer.hpp"
#include <memory>

int main() {
    auto encoder = std::make_unique<BrotherL1222Encoder>();
    auto telemetry = std::make_unique<TelemetryServer>(Config::telemetry_socket_path());
    auto logger = std::make_unique<StructuredLogger>(Config::saude_log_path(),
                                                     Config::errors_log_path());
    PrintDaemon daemon(std::move(encoder), std::move(telemetry), std::move(logger));
    daemon.run();
    return 0;
}
