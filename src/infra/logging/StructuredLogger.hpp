#ifndef STRUCTURED_LOGGER_HPP
#define STRUCTURED_LOGGER_HPP

#include "../../domain/entities/PrinterStatus.hpp"
#include "../../domain/interface/ILogger.hpp"

#include <cstddef>
#include <mutex>
#include <string>
#include <string_view>

class StructuredLogger : public ILogger {
public:
    static constexpr std::size_t DEFAULT_MAX_BYTES = 5UL * 1024UL * 1024UL;
    static constexpr std::size_t DEFAULT_KEEP = 3;

    StructuredLogger(std::string info_path,
                     std::string error_path,
                     std::size_t max_bytes = DEFAULT_MAX_BYTES,
                     std::size_t keep = DEFAULT_KEEP);
    ~StructuredLogger() noexcept override = default;

    StructuredLogger(const StructuredLogger&) = delete;
    StructuredLogger& operator=(const StructuredLogger&) = delete;
    StructuredLogger(StructuredLogger&&) = delete;
    StructuredLogger& operator=(StructuredLogger&&) = delete;

    void log(LogLevel level, std::string_view message) override;
    void set_min_level(LogLevel level);

    // Categoria printer_status com payload JSON tipado:
    // { "ts": "...", "category": "printer_status", "code": 10001,
    //   "display": "READY", "online": true, "page_count": 7900,
    //   "toner_pct": 87, "drum_pct": 95, "jam_count": 3 }
    void log_printer_status(const StatusInfo& info,
                            const SupplyLevels& supplies,
                            const MaintenanceAlerts& alerts);

private:
    static void write_record(const std::string& path, LogLevel level, std::string_view message);
    void rotate_if_needed(const std::string& path) const;

    std::string info_path_;
    std::string error_path_;
    std::size_t max_bytes_;
    std::size_t keep_;
    LogLevel min_level_{LogLevel::Debug};
    std::mutex mu_;
};

#endif
