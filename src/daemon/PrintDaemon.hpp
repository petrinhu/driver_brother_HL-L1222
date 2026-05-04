#ifndef PRINT_DAEMON_HPP
#define PRINT_DAEMON_HPP

#include "../infra/encoders/BrotherL1222Encoder.hpp"
#include "../infra/telemetry/TelemetryServer.hpp"
#include <memory>

class PrintDaemon {
public:
    PrintDaemon(std::unique_ptr<IPrinterEncoder> encoder);
    void run();

private:
    std::unique_ptr<IPrinterEncoder> encoder_;
    TelemetryServer telemetry_;
};

#endif // PRINT_DAEMON_HPP
