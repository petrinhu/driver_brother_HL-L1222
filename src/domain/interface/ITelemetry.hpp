#ifndef ITELEMETRY_HPP
#define ITELEMETRY_HPP

#include "../entities/TelemetryEvent.hpp"

#include <string>

class ITelemetry {
public:
    ITelemetry() = default;
    virtual ~ITelemetry() = default;
    ITelemetry(const ITelemetry&) = delete;
    ITelemetry& operator=(const ITelemetry&) = delete;
    ITelemetry(ITelemetry&&) = delete;
    ITelemetry& operator=(ITelemetry&&) = delete;

    virtual void start() = 0;
    virtual void broadcast(const std::string& message) const = 0;

    // Broadcast tipado (E10.2.1). Implementação default serializa
    // event como JSON e chama broadcast(json_string).
    void broadcast_event(const UsbPressureEvent& event) const;
    void broadcast_event(const JobLifecycleEvent& event) const;
};

#endif
