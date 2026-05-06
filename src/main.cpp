#include "daemon/PrintDaemon.hpp"
#include "domain/entities/JobConfig.hpp"
#include "infra/config/Config.hpp"
#include "infra/encoders/BrotherBlockEncoder.hpp"
#include "infra/logging/StructuredLogger.hpp"
#include "infra/telemetry/TelemetryServer.hpp"

#include <cstdlib>
#include <memory>
#include <string>

namespace {

std::optional<std::string> env_str(const char* name) {
    const char* v = std::getenv(name);
    if (v == nullptr || *v == '\0') return std::nullopt;
    return std::string(v);
}

std::optional<std::uint16_t> env_u16(const char* name) {
    if (auto s = env_str(name); s) {
        try {
            return static_cast<std::uint16_t>(std::stoul(*s));
        } catch (...) {
            return std::nullopt;
        }
    }
    return std::nullopt;
}

std::optional<std::uint32_t> env_u32(const char* name) {
    if (auto s = env_str(name); s) {
        try {
            return static_cast<std::uint32_t>(std::stoul(*s));
        } catch (...) {
            return std::nullopt;
        }
    }
    return std::nullopt;
}

std::optional<bool> env_bool(const char* name) {
    if (auto s = env_str(name); s) {
        return *s == "1" || *s == "ON" || *s == "on" || *s == "true" || *s == "TRUE";
    }
    return std::nullopt;
}

}  // namespace

int main() {
    constexpr std::size_t DEFAULT_LINE_BYTES = 620;
    std::size_t line_bytes = DEFAULT_LINE_BYTES;
    if (auto v = env_u32("BR_LINE_BYTES"); v && *v > 0) {
        line_bytes = *v;
    }

    JobConfig cfg;
    if (auto v = env_str("BR_JOB_NAME"); v) cfg.job_name = *v;
    cfg.copies = env_u16("BR_COPIES");
    cfg.resolution = env_u16("BR_RESOLUTION");
    cfg.paper = env_str("BR_PAPER");
    cfg.media_type = env_str("BR_MEDIA");
    cfg.source_tray = env_str("BR_TRAY");
    cfg.orientation = env_str("BR_ORIENTATION");
    cfg.economode = env_bool("BR_ECONOMODE");
    cfg.hqm_mode = env_bool("BR_HQMMODE");
    cfg.paper_feed_speed = env_str("BR_PAPERFEEDSPEED");
    cfg.right_margin = env_u32("BR_RIGHTMARGIN");
    cfg.page_protect = env_str("BR_PAGEPROTECT");
    cfg.out_bin = env_str("BR_OUTBIN");
    cfg.auto_sleep = env_u32("BR_AUTOSLEEP");
    cfg.timeout_sleep = env_u32("BR_TIMEOUTSLEEP");
    cfg.driver_id = env_str("BR_DRIVER_ID");
    cfg.login_user = env_str("BR_LOGINUSER");
    cfg.nodename = env_str("BR_NODENAME");
    cfg.printlog_timestamp = env_str("BR_PRINTLOG_TIMESTAMP");
    cfg.jobtime = env_str("BR_JOBTIME");

    auto encoder = std::make_unique<BrotherBlockEncoder>(line_bytes, cfg, 128);
    auto telemetry = std::make_unique<TelemetryServer>(Config::telemetry_socket_path());
    auto logger = std::make_unique<StructuredLogger>(Config::saude_log_path(),
                                                     Config::errors_log_path());
    PrintDaemon daemon(std::move(encoder), std::move(telemetry), std::move(logger));
    daemon.run();
    return 0;
}
