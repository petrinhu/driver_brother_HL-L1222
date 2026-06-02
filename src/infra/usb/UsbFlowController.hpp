#ifndef USB_FLOW_CONTROLLER_HPP
#define USB_FLOW_CONTROLLER_HPP

#include "../../domain/entities/PrinterStatus.hpp"

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>

// Anti-trave: orquestra leitura periódica de status via callback +
// detecta condições de pressão (buffer cheio, paper out, jam, sleep
// pós-erro) e exige pausa pelo daemon. Watchdog aborta após timeout
// sem progresso (E10.1.x).
//
// Não acessa hardware diretamente; recebe StatusFetcher callable.
// PrintDaemon faz wire `[&]{ return printer_status_->printer_status(); }`.
class UsbFlowController {
public:
    using StatusFetcher = std::function<StatusInfo()>;

    struct Config {
        // Intervalo entre status checks (em bytes enviados).
        std::uint64_t status_check_every_bytes = 1024UL * 64UL;  // 64 KB
        // Watchdog: se nenhum progresso (tick) por este intervalo,
        // sinaliza abort.
        std::chrono::seconds watchdog_timeout{30};
    };

    explicit UsbFlowController(StatusFetcher fetcher, Config cfg);
    explicit UsbFlowController(StatusFetcher fetcher);

    // Chamar após cada chunk processado/enviado.
    // Retorna: true = pode continuar; false = pause/abort solicitado
    // (consultar last_reason() / should_abort()).
    [[nodiscard]] bool tick(std::uint64_t bytes_sent_total);

    // Sinal explícito que o daemon deve abortar (vs apenas pausar).
    [[nodiscard]] bool should_abort() const noexcept { return abort_; }

    [[nodiscard]] const std::string& last_reason() const noexcept { return reason_; }
    [[nodiscard]] const StatusInfo& last_status() const noexcept { return last_status_; }

    // CODE PJL emitido pela HL-L1222 quando uma página densa 600dpi
    // excede ~1 MB de RAM da impressora (MEM.3.2). É fatal pro job
    // corrente: a página já foi descartada internamente, repetir não
    // recupera. Confirmado via libusb POC (@PJL USTATUS DEVICE).
    static constexpr std::uint32_t MEMORY_FULL_CODE = 30016;

    static bool is_pause_code(std::uint32_t code) noexcept;
    static bool is_abort_code(std::uint32_t code) noexcept;

    // True somente para MEMORY FULL (30016). Helper explícito pra quem
    // precisa distinguir esta condição das demais aborts fatais
    // (cover open, jam) — mensagem de erro user-facing é específica.
    static bool is_memory_full(std::uint32_t code) noexcept;

private:
    StatusFetcher fetcher_;
    Config cfg_;
    std::uint64_t last_check_bytes_ = 0;
    std::chrono::steady_clock::time_point last_progress_;
    bool abort_ = false;
    std::string reason_;
    StatusInfo last_status_;
};

#endif  // USB_FLOW_CONTROLLER_HPP
