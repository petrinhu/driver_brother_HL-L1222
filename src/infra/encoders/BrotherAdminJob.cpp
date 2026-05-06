#include "BrotherAdminJob.hpp"

#include <utility>

namespace {

constexpr const char* UEL = "\x1B%-12345X";

void emit_str(std::string& s, const char* op, const char* key,
              const std::optional<std::string>& v) {
    if (v && !v->empty()) {
        s += "@PJL ";
        s += op;
        s += " ";
        s += key;
        s += " = ";
        s += *v;
        s += "\r\n";
    }
}

void emit_u32(std::string& s, const char* op, const char* key,
              const std::optional<std::uint32_t>& v) {
    if (v) {
        s += "@PJL ";
        s += op;
        s += " ";
        s += key;
        s += " = ";
        s += std::to_string(*v);
        s += "\r\n";
    }
}

void emit_bool(std::string& s, const char* op, const char* key,
               const std::optional<bool>& v) {
    if (v) {
        s += "@PJL ";
        s += op;
        s += " ";
        s += key;
        s += " = ";
        s += (*v ? "ON" : "OFF");
        s += "\r\n";
    }
}

}  // namespace

BrotherAdminJob::BrotherAdminJob(JobConfig config, bool persist)
    : config_(std::move(config)), persist_(persist) {}

std::vector<std::uint8_t> BrotherAdminJob::serialize() const {
    const char* op = persist_ ? "DEFAULT" : "SET";
    std::string s;
    s += UEL;
    s += "@PJL\r\n";
    s += "@PJL JOB NAME=\"" + config_.job_name + "\"\r\n";

    emit_u32(s, op, "AUTOSLEEP", config_.auto_sleep);
    emit_u32(s, op, "TIMEOUTSLEEP", config_.timeout_sleep);
    emit_bool(s, op, "ECONOMODE", config_.economode);
    emit_bool(s, op, "HQMMODE", config_.hqm_mode);
    emit_str(s, op, "PAPER", config_.paper);
    emit_str(s, op, "MEDIATYPE", config_.media_type);
    emit_str(s, op, "SOURCETRAY", config_.source_tray);
    emit_u32(s, op, "RESOLUTION",
             config_.resolution.has_value()
                 ? std::optional<std::uint32_t>(*config_.resolution)
                 : std::nullopt);
    emit_u32(s, op, "COPY",
             config_.copies.has_value()
                 ? std::optional<std::uint32_t>(*config_.copies)
                 : std::nullopt);
    emit_str(s, op, "OUTBIN", config_.out_bin);
    emit_str(s, op, "PAGEPROTECT", config_.page_protect);
    emit_str(s, op, "ORIENTATION", config_.orientation);
    emit_str(s, op, "PAPERFEEDSPEED", config_.paper_feed_speed);

    s += "@PJL EOJ NAME=\"" + config_.job_name + "\"\r\n";
    s += UEL;
    return {s.begin(), s.end()};
}
