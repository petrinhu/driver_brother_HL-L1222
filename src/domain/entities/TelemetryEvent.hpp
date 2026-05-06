#ifndef TELEMETRY_EVENT_HPP
#define TELEMETRY_EVENT_HPP

#include <cstdint>
#include <optional>
#include <string>

// Eventos tipados broadcastados por `ITelemetry::broadcast_event(...)`
// (E10.2.1). Substitui broadcast(string) free-form por payload
// estruturado JSON, consumível pela GUI (LogViewerWidget) e
// monitores externos.

// Snapshot de pressão USB durante envio de job. Emitido periodicamente
// pelo daemon enquanto há bytes em trânsito.
struct UsbPressureEvent {
    std::uint64_t bytes_in_flight = 0;     // ainda não confirmados
    std::uint64_t bytes_sent_total = 0;    // acumulado do job
    std::uint32_t printer_code = 0;        // último PJL CODE conhecido
    std::string printer_display;            // último DISPLAY conhecido
    bool printer_online = false;
    std::uint32_t backpressure_retries = 0; // # vezes que daemon pausou
                                             // por status non-READY
    std::uint32_t watchdog_seconds_left = 0; // tempo até watchdog
                                              // disparar abort
};

// Marco de ciclo de vida do job: started/page-done/finished/aborted.
enum class JobLifecycleStage : std::uint8_t {
    Started,
    PageProcessed,
    CheckpointRestart,  // E10.1.3 page-by-page
    Finished,
    Aborted,
};

struct JobLifecycleEvent {
    JobLifecycleStage stage = JobLifecycleStage::Started;
    std::string job_name;
    std::optional<std::uint32_t> page_index;  // 1-based
    std::optional<std::string> reason;         // abort/checkpoint reason
};

#endif  // TELEMETRY_EVENT_HPP
