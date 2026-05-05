#ifndef ITELEMETRY_HPP
#define ITELEMETRY_HPP

#include <string>

class ITelemetry {
public:
    virtual ~ITelemetry() = default;
    virtual void start() = 0;
    virtual void broadcast(const std::string& message) const = 0;
};

#endif
