#ifndef LIBUSB_BACKCHANNEL_HPP
#define LIBUSB_BACKCHANNEL_HPP

#include "../../domain/entities/PjlResponse.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

// MEM.3.2 — back-channel via libusb-1.0 (EP 0x82 IN) para a Brother
// HL-L1222.
//
// Por que libusb e não /dev/usb/lpN: o módulo usblp do kernel está
// blacklisted neste setup (scripts/modprobe.d/blacklist-usblp.conf), logo
// /dev/usb/lpN NÃO existe. O device só é acessível via libusb (node
// /dev/bus/usb/BBB/DDD, grupo lp dá R/W). Isto vale para os consumidores
// STANDALONE (admin CLI, GUI), quando nenhum job CUPS detém o claim.
//
// ATENÇÃO: dentro do filtro CUPS NÃO use esta classe — o backend `usb`
// detém o claim exclusivo do device durante o job e o claim_interface
// falharia (LIBUSB_ERROR_BUSY). Lá usa-se cupsBackChannelRead (vide
// MemoryFullDetector).
//
// Implementação por dlopen("libusb-1.0.so.0"): NÃO adiciona dependência
// de build (sem header libusb1-devel, sem find_package). Mesma mecânica
// do POC /tmp/pjl_query.py. Se a .so não carregar, degrada graciosamente
// (is_open()==false). API espelha BackchannelReader para ser drop-in.
class LibusbBackchannel {
public:
    using ResponseCallback = std::function<void(const PjlResponse&)>;

    // Brother HL-L1222: VID 0x04F9, PID 0x0738. EP OUT 0x01, EP IN 0x82.
    explicit LibusbBackchannel(std::uint16_t vid = 0x04F9,
                               std::uint16_t pid = 0x0738);
    ~LibusbBackchannel();

    LibusbBackchannel(const LibusbBackchannel&) = delete;
    LibusbBackchannel& operator=(const LibusbBackchannel&) = delete;
    LibusbBackchannel(LibusbBackchannel&&) = delete;
    LibusbBackchannel& operator=(LibusbBackchannel&&) = delete;

    [[nodiscard]] bool is_open() const noexcept { return open_; }

    void on_response(ResponseCallback cb) { callback_ = std::move(cb); }

    // Envia UEL + @PJL + cmd + UEL no EP OUT. Timeout interno curto.
    [[nodiscard]] bool send_query(std::string_view command);

    // Drena o EP IN sem timeout longo (poucas rodadas rápidas).
    void drain();

    // Poll iterativo do EP IN até timeout, parseia, dispara callback.
    // Retorna número de responses entregues.
    [[nodiscard]] std::size_t poll(std::chrono::milliseconds timeout);

    [[nodiscard]] std::string_view raw_buffer() const noexcept {
        return raw_buf_;
    }

private:
    struct Impl;          // esconde handles libusb (PIMPL via dlopen)
    Impl* impl_ = nullptr;

    std::uint16_t vid_;
    std::uint16_t pid_;
    bool open_ = false;
    std::string raw_buf_;
    ResponseCallback callback_;

    [[nodiscard]] std::size_t flush_responses();
    // Lê um bloco do EP IN com timeout (ms). Retorna bytes lidos (0 se
    // nada / timeout). Append em raw_buf_.
    [[nodiscard]] int read_block(int timeout_ms);
};

#endif  // LIBUSB_BACKCHANNEL_HPP
