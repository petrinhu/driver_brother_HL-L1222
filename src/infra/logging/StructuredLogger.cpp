#include "StructuredLogger.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <utility>

namespace {

const char* level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "UNKNOWN";
}

std::string iso8601_utc_now() {
    namespace chrono = std::chrono;
    const auto now = chrono::system_clock::now();
    const auto secs = chrono::time_point_cast<chrono::seconds>(now);
    const auto ms   = chrono::duration_cast<chrono::milliseconds>(now - secs).count();
    const std::time_t t = chrono::system_clock::to_time_t(secs);

    std::tm gm{};
    gmtime_r(&t, &gm);

    std::ostringstream out;
    out << std::put_time(&gm, "%Y-%m-%dT%H:%M:%S")
        << '.' << std::setw(3) << std::setfill('0') << ms << 'Z';
    return out.str();
}

std::string json_escape(std::string_view in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (const char c : in) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    const int n = std::snprintf(buf, sizeof(buf), "\\u%04x",
                                                static_cast<unsigned int>(c));
                    if (n > 0) {
                        out.append(buf, static_cast<std::size_t>(n));
                    }
                } else {
                    out += c;
                }
        }
    }
    return out;
}

}  // namespace

StructuredLogger::StructuredLogger(std::string info_path,
                                   std::string error_path,
                                   std::size_t max_bytes,
                                   std::size_t keep)
    : info_path_(std::move(info_path)),
      error_path_(std::move(error_path)),
      max_bytes_(max_bytes),
      keep_(keep) {}

void StructuredLogger::set_min_level(LogLevel level) {
    std::lock_guard guard(mu_);
    min_level_ = level;
}

void StructuredLogger::log(LogLevel level, std::string_view message) {
    std::lock_guard guard(mu_);
    if (static_cast<int>(level) < static_cast<int>(min_level_)) {
        return;
    }
    const std::string& target = (level == LogLevel::Info || level == LogLevel::Debug)
                                    ? info_path_
                                    : error_path_;
    rotate_if_needed(target);
    write_record(target, level, message);
}

void StructuredLogger::write_record(const std::string& path,
                                    LogLevel level,
                                    std::string_view message) {
    std::ofstream out(path, std::ios::app);
    if (!out.is_open()) {
        return;
    }
    out << R"({"timestamp":")" << iso8601_utc_now()
        << R"(","level":")"    << level_name(level)
        << R"(","message":")"  << json_escape(message)
        << "\"}\n";
}

void StructuredLogger::log_printer_status(const StatusInfo& info,
                                          const SupplyLevels& supplies,
                                          const MaintenanceAlerts& alerts) {
    std::lock_guard guard(mu_);
    rotate_if_needed(info_path_);

    std::ofstream out(info_path_, std::ios::app);
    if (!out.is_open()) {
        return;
    }

    out << R"({"timestamp":")" << iso8601_utc_now()
        << R"(","category":"printer_status")"
        << R"(,"code":)" << info.code
        << R"(,"display":")" << json_escape(info.display) << '"'
        << R"(,"online":)" << (info.online ? "true" : "false");

    if (info.page_count) {
        out << R"(,"page_count":)" << *info.page_count;
    }
    if (supplies.toner_remaining_pct) {
        out << R"(,"toner_pct":)" << static_cast<int>(*supplies.toner_remaining_pct);
    }
    if (supplies.drum_remaining_pct) {
        out << R"(,"drum_pct":)" << static_cast<int>(*supplies.drum_remaining_pct);
    }
    if (supplies.coverage_pct) {
        out << R"(,"coverage_pct":)" << *supplies.coverage_pct;
    }
    if (alerts.jam_count) {
        out << R"(,"jam_count":)" << *alerts.jam_count;
    }
    if (alerts.next_care_pages) {
        out << R"(,"next_care_pages":)" << *alerts.next_care_pages;
    }
    out << "}\n";
}

void StructuredLogger::rotate_if_needed(const std::string& path) const {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        return;
    }
    const auto size = fs::file_size(path, ec);
    if (ec || size < max_bytes_) {
        return;
    }

    if (keep_ == 0) {
        fs::remove(path, ec);
        return;
    }

    const auto last = path + "." + std::to_string(keep_);
    fs::remove(last, ec);

    for (std::size_t i = keep_; i >= 2; --i) {
        const auto src = path + "." + std::to_string(i - 1);
        const auto dst = path + "." + std::to_string(i);
        if (fs::exists(src, ec)) {
            fs::rename(src, dst, ec);
        }
    }

    fs::rename(path, path + ".1", ec);
}
