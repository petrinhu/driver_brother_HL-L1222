#include "UsbFlowController.hpp"

#include <utility>

// Códigos PJL conhecidos para a HL-L1222 (vide docs/HARDWARE_SPEC.md).
//   10001 = READY
//   10003 = WARMING UP
//   10006 = PRINTING
//   40000 = SLEEP (não-fatal; pode acordar)
//   30000-39999 = WARNING (paper low, toner low, ...) — soft pause
//   50000-59999 = ERROR fatal (cover open, paper jam, no paper, no toner)
//                 sem possibilidade de auto-recovery sem ação humana.
//
// Para L1222 entry-level a tabela exata varia; usamos heurística por
// faixa. Códigos exatos podem ser refinados em VAL.x conforme novos
// fixtures.
bool UsbFlowController::is_pause_code(std::uint32_t code) noexcept {
    if (code == 10001 || code == 10003 || code == 10006 || code == 40000) {
        return false;  // ok / transient — não pausar.
    }
    return code >= 30000 && code < 50000;  // warning band → pausa.
}

bool UsbFlowController::is_abort_code(std::uint32_t code) noexcept {
    return code >= 50000;
}

UsbFlowController::UsbFlowController(StatusFetcher fetcher, Config cfg)
    : fetcher_(std::move(fetcher)),
      cfg_(cfg),
      last_progress_(std::chrono::steady_clock::now()) {}

UsbFlowController::UsbFlowController(StatusFetcher fetcher)
    : UsbFlowController(std::move(fetcher), Config{}) {}

bool UsbFlowController::tick(std::uint64_t bytes_sent_total) {
    const auto now = std::chrono::steady_clock::now();

    // Watchdog: se passou tempo sem progresso = abort.
    if (now - last_progress_ > cfg_.watchdog_timeout) {
        abort_ = true;
        reason_ = "watchdog timeout: no chunk progress for "
                  + std::to_string(cfg_.watchdog_timeout.count()) + "s";
        return false;
    }
    last_progress_ = now;

    // Checa status periodicamente conforme bytes enviados.
    if (bytes_sent_total - last_check_bytes_ < cfg_.status_check_every_bytes) {
        return true;  // ainda dentro da janela — sem checagem.
    }
    last_check_bytes_ = bytes_sent_total;

    if (!fetcher_) return true;

    last_status_ = fetcher_();

    if (!last_status_.online) {
        abort_ = true;
        reason_ = "printer offline (CODE=" + std::to_string(last_status_.code)
                  + " DISPLAY=" + last_status_.display + ")";
        return false;
    }
    if (is_abort_code(last_status_.code)) {
        abort_ = true;
        reason_ = "abort code CODE=" + std::to_string(last_status_.code)
                  + " DISPLAY=" + last_status_.display;
        return false;
    }
    if (is_pause_code(last_status_.code)) {
        reason_ = "pause code CODE=" + std::to_string(last_status_.code)
                  + " DISPLAY=" + last_status_.display;
        return false;  // pausa soft.
    }
    reason_.clear();
    return true;
}
