#ifndef ILOGGER_HPP
#define ILOGGER_HPP

#include <cstdint>
#include <string_view>

enum class LogLevel : std::uint8_t {
    Debug,
    Info,
    Warn,
    Error,
};

class ILogger {
public:
    ILogger() = default;
    virtual ~ILogger() = default;
    ILogger(const ILogger&) = delete;
    ILogger& operator=(const ILogger&) = delete;
    ILogger(ILogger&&) = delete;
    ILogger& operator=(ILogger&&) = delete;

    virtual void log(LogLevel level, std::string_view message) = 0;

    void debug(std::string_view m) { log(LogLevel::Debug, m); }
    void info(std::string_view m)  { log(LogLevel::Info, m); }
    void warn(std::string_view m)  { log(LogLevel::Warn, m); }
    void error(std::string_view m) { log(LogLevel::Error, m); }
};

#endif
