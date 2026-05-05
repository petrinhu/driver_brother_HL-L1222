#ifndef TELEMETRY_SERVER_HPP
#define TELEMETRY_SERVER_HPP

#include "../../domain/interface/ITelemetry.hpp"
#include <memory>
#include <string>

class TelemetryServer : public ITelemetry {
public:
    explicit TelemetryServer(const std::string& socket_path);
    ~TelemetryServer() noexcept override;

    TelemetryServer(const TelemetryServer&) = delete;
    TelemetryServer& operator=(const TelemetryServer&) = delete;
    TelemetryServer(TelemetryServer&&) = delete;
    TelemetryServer& operator=(TelemetryServer&&) = delete;

    void start() override;
    void broadcast(const std::string& message) const override;
    [[nodiscard]] bool is_running() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

#endif
