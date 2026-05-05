#ifndef ITELEMETRY_HPP
#define ITELEMETRY_HPP

#include <string>

class ITelemetry {
public:
    virtual ~ITelemetry() = default;
    virtual void start() = 0;
    virtual void broadcast(const std::string& message) = 0;
};

#endif
