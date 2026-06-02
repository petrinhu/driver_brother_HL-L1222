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
bool UsbFlowController::is_memory_full(std::uint32_t code) noexcept {
    return code == MEMORY_FULL_CODE;
}

bool UsbFlowController::is_pause_code(std::uint32_t code) noexcept {
    if (code == 10001 || code == 10003 || code == 10006 || code == 40000) {
        return false;  // ok / transient — não pausar.
    }
    // MEMORY FULL está na faixa warning (30xxx) mas NÃO é recuperável por
    // pausa: a página já estourou a RAM da impressora. Trata como abort.
    if (is_memory_full(code)) {
        return false;
    }
    return code >= 30000 && code < 50000;  // warning band → pausa.
}

bool UsbFlowController::is_abort_code(std::uint32_t code) noexcept {
    // MEMORY FULL (30016) aborta o job apesar de estar abaixo da faixa
    // fatal genérica (>=50000). Erro honesto: melhor falhar o job que
    // reportar "completed" e descartar silenciosamente (silent-discard).
    if (is_memory_full(code)) {
        return true;
    }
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
    if (is_memory_full(last_status_.code)) {
        abort_ = true;
        reason_ = "memory full CODE=" + std::to_string(last_status_.code)
                  + " DISPLAY=" + last_status_.display
                  + " (pagina densa excede 1 MB RAM)";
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
