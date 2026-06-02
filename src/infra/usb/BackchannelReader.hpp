#ifndef BACKCHANNEL_READER_HPP
#define BACKCHANNEL_READER_HPP

#include "../../domain/entities/PjlResponse.hpp"

#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

class LibusbBackchannel;  // fwd: backend opcional via dlopen

// Lê o canal Bulk IN da impressora HL-L1222 via /dev/usb/lpN, parseia
// respostas PJL e despacha por callback.
//
// Modelo:
//   - Não-bloqueante por default (O_RDWR | O_NONBLOCK).
//   - poll(timeout) lê N bytes disponíveis, alimenta buffer interno,
//     e quando detecta linhas terminadas em \r\n + um \f ou EOF lógico
//     entrega responses parseadas via callback.
//   - send_query(cmd) escreve o PJL UEL+@PJL+cmd+UEL no fd e dispara
//     wake-up se a impressora estiver dormindo.
//
// Caso de uso típico: daemon ou GUI fazem `auto reader = ...; reader->
// on_response([](const PjlResponse& r){ ... }); reader->send_query("INFO
// STATUS"); reader->poll(2s);`.
class BackchannelReader {
public:
    using ResponseCallback = std::function<void(const PjlResponse&)>;

    // Transporte do back-channel:
    //   LpNodeOnly      — comportamento legado: só /dev/usb/lpN (usblp).
    //                     Default, preserva semântica histórica.
    //   LibusbFallback  — se /dev/usb/lpN não abrir, tenta libusb
    //                     (EP 0x82 IN) via LibusbBackchannel. Necessário
    //                     neste setup pois usblp está blacklisted (MEM.3.2).
    enum class Transport { LpNodeOnly, LibusbFallback };

    explicit BackchannelReader(const std::string& device_path = "/dev/usb/lp0",
                               Transport transport = Transport::LpNodeOnly);
    ~BackchannelReader();

    BackchannelReader(const BackchannelReader&) = delete;
    BackchannelReader& operator=(const BackchannelReader&) = delete;
    BackchannelReader(BackchannelReader&&) = delete;
    BackchannelReader& operator=(BackchannelReader&&) = delete;

    // Aberto se há transporte ativo: /dev/usb/lpN OU fallback libusb.
    [[nodiscard]] bool is_open() const noexcept;

    void on_response(ResponseCallback cb);

    // Envia query PJL. Formato: UEL + @PJL\r\n + @PJL <cmd>\r\n + UEL.
    // Abre `/dev/usb/lpN` apenas durante o write e fecha imediatamente
    // (evita lock usblp single-writer que conflita com CUPS backend).
    [[nodiscard]] bool send_query(std::string_view command);

    // Drena dados pendentes do backchannel sem timeout. Open + read +
    // close transient.
    void drain();

    // Faz poll do backchannel até timeout, parseia respostas completas,
    // dispara callback. fd aberto apenas durante a duração do poll.
    // Retorna número de respostas entregues.
    [[nodiscard]] std::size_t poll(std::chrono::milliseconds timeout);

    // Buffer cru recebido até agora (não-parseado). Útil pra debug.
    [[nodiscard]] std::string_view raw_buffer() const noexcept {
        return raw_buf_;
    }

private:
    std::string device_path_;
    bool device_path_valid_ = false;
    std::string raw_buf_;
    ResponseCallback callback_;

    // Backend libusb opcional. Não-nulo só quando Transport::LibusbFallback
    // e o /dev/usb/lpN não estava disponível mas o device existe via libusb.
    std::unique_ptr<LibusbBackchannel> libusb_;
    [[nodiscard]] bool using_libusb() const noexcept {
        return libusb_ != nullptr;
    }

    [[nodiscard]] int open_op() const;
    static void close_op(int fd);
    [[nodiscard]] std::size_t flush_responses();
};

#endif  // BACKCHANNEL_READER_HPP
