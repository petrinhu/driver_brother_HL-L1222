#ifndef MEMORY_FULL_DETECTOR_HPP
#define MEMORY_FULL_DETECTOR_HPP

#include <cstdint>
#include <string>
#include <string_view>

// MEM.3.2 — detector stateful de MEMORY FULL (CODE=30016) a partir do
// fluxo de back-channel PJL da HL-L1222.
//
// Fonte do buffer:
//   - No filtro CUPS (rastertobrother): cupsBackChannelRead() entrega o
//     que o backend `usb` recebeu da impressora (EP 0x82 IN). O filtro
//     NÃO pode usar libusb direto: o backend detém o claim exclusivo do
//     device durante o job. cupsBackChannelRead é a API oficial e livre
//     de contenção.
//   - Nos consumidores standalone (admin CLI, GUI): o buffer vem do
//     BackchannelReader (libusb EP 0x82) quando nenhum job CUPS está
//     ativo.
//
// O detector é PURO em relação a I/O: recebe bytes via feed(), não abre
// nada. Isso o torna unit-testável sem CUPS nem hardware.
//
// Stateful por dois motivos reais do hardware:
//   1. O back-channel é assíncrono/laggy: o 30016 pode chegar num chunk
//      posterior ao envio. Uma vez visto, o latch fica "sticky".
//   2. Frames podem chegar fragmentados (a linha "CODE=30016" cortada
//      entre duas leituras). Mantemos um prefixo residual e remontamos.
class MemoryFullDetector {
public:
    // CODE PJL de MEMORY FULL na HL-L1222.
    static constexpr std::uint32_t MEMORY_FULL_CODE = 30016;

    // Alimenta um chunk de back-channel. Retorna true SE este feed
    // detectou MEMORY FULL pela primeira vez (edge). memory_full()
    // reflete o estado acumulado (level). Não lança.
    bool feed(std::string_view chunk);

    // Estado acumulado: já vimos MEMORY FULL em algum feed?
    [[nodiscard]] bool memory_full() const noexcept { return memory_full_; }

    // Último CODE PJL parseado (0 se nenhum). Útil pra log/diagnóstico.
    [[nodiscard]] std::uint32_t last_code() const noexcept { return last_code_; }

    // Mensagem de erro user-facing estável. O filtro CUPS prefixa "ERROR: "
    // e escreve no stderr; CUPS captura como erro do job.
    [[nodiscard]] static std::string error_message();

private:
    std::string pending_;            // prefixo residual (frame fragmentado)
    bool memory_full_ = false;       // latch sticky
    std::uint32_t last_code_ = 0;
};

#endif  // MEMORY_FULL_DETECTOR_HPP
