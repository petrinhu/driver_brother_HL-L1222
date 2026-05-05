#include "daemon/PrintDaemon.hpp"
#include "infra/config/Config.hpp"
#include "infra/encoders/BrotherL1222Encoder.hpp"
#include "infra/telemetry/TelemetryServer.hpp"
#include <memory>

int main() {
    auto encoder = std::make_unique<BrotherL1222Encoder>();
    auto telemetry = std::make_unique<TelemetryServer>(Config::telemetry_socket_path());
    PrintDaemon daemon(std::move(encoder), std::move(telemetry));
    daemon.run();
    return 0;
}
