#include "ITelemetry.hpp"

#include <sstream>
#include <string>

namespace {

// JSON escape mínimo: aspas, backslash, control chars.
std::string escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x",
                                  static_cast<unsigned int>(c));
                    out.append(buf);
                } else {
                    out += c;
                }
        }
    }
    return out;
}

const char* lifecycle_str(JobLifecycleStage s) {
    switch (s) {
        case JobLifecycleStage::Started:           return "started";
        case JobLifecycleStage::PageProcessed:     return "page_processed";
        case JobLifecycleStage::CheckpointRestart: return "checkpoint_restart";
        case JobLifecycleStage::Finished:          return "finished";
        case JobLifecycleStage::Aborted:           return "aborted";
    }
    return "unknown";
}

}  // namespace

void ITelemetry::broadcast_event(const UsbPressureEvent& e) const {
    std::ostringstream o;
    o << "{\"event\":\"usb_pressure\""
      << ",\"bytes_in_flight\":" << e.bytes_in_flight
      << ",\"bytes_sent_total\":" << e.bytes_sent_total
      << ",\"printer_code\":" << e.printer_code
      << ",\"printer_display\":\"" << escape(e.printer_display) << "\""
      << ",\"printer_online\":" << (e.printer_online ? "true" : "false")
      << ",\"backpressure_retries\":" << e.backpressure_retries
      << ",\"watchdog_seconds_left\":" << e.watchdog_seconds_left
      << "}";
    broadcast(o.str());
}

void ITelemetry::broadcast_event(const JobLifecycleEvent& e) const {
    std::ostringstream o;
    o << "{\"event\":\"job_lifecycle\""
      << ",\"stage\":\"" << lifecycle_str(e.stage) << "\""
      << ",\"job_name\":\"" << escape(e.job_name) << "\"";
    if (e.page_index) {
        o << ",\"page_index\":" << *e.page_index;
    }
    if (e.reason) {
        o << ",\"reason\":\"" << escape(*e.reason) << "\"";
    }
    o << "}";
    broadcast(o.str());
}
