#ifndef PRINT_DAEMON_HPP
#define PRINT_DAEMON_HPP

#include "../domain/interface/ILogger.hpp"
#include "../domain/interface/IPrinterEncoder.hpp"
#include "../domain/interface/ITelemetry.hpp"
#include <memory>

class CupsGateway;

class PrintDaemon {
public:
    PrintDaemon(std::unique_ptr<IPrinterEncoder> encoder,
                std::unique_ptr<ITelemetry> telemetry,
                std::unique_ptr<ILogger> logger);
    PrintDaemon(std::unique_ptr<IPrinterEncoder> encoder,
                std::unique_ptr<ITelemetry> telemetry,
                std::unique_ptr<ILogger> logger,
                std::unique_ptr<CupsGateway> gateway);
    ~PrintDaemon();

    PrintDaemon(const PrintDaemon&) = delete;
    PrintDaemon& operator=(const PrintDaemon&) = delete;
    PrintDaemon(PrintDaemon&&) = delete;
    PrintDaemon& operator=(PrintDaemon&&) = delete;

    void run();

private:
    std::unique_ptr<IPrinterEncoder> encoder_;
    std::unique_ptr<ITelemetry> telemetry_;
    std::unique_ptr<ILogger> logger_;
    std::unique_ptr<CupsGateway> gateway_;
};

#endif // PRINT_DAEMON_HPP
