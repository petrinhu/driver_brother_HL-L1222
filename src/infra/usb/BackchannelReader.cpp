#include "BackchannelReader.hpp"
#include "LibusbBackchannel.hpp"
#include "PjlResponseParser.hpp"

#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>

namespace {

constexpr const char* UEL = "\x1B%-12345X";

}  // namespace

BackchannelReader::BackchannelReader(const std::string& device_path,
                                     Transport transport)
    : device_path_(device_path) {
    // Quick probe: tenta abrir + fecha logo. Confirma device existe e
    // é acessível, sem manter o fd preso (usblp Linux só aceita 1
    // writer; manter fd aberto bloqueia CUPS backend de imprimir).
    int fd = ::open(device_path_.c_str(), O_RDWR | O_NONBLOCK);
    if (fd >= 0) {
        device_path_valid_ = true;
        ::close(fd);
    }

    // MEM.3.2: se o /dev/usb/lpN não abriu (usblp blacklisted neste setup)
    // e o caller pediu fallback, tenta libusb (EP 0x82 IN). Mantém a API
    // pública idêntica — send_query/poll/drain roteiam pro backend ativo.
    if (!device_path_valid_ && transport == Transport::LibusbFallback) {
        auto bc = std::make_unique<LibusbBackchannel>();
        if (bc->is_open()) {
            libusb_ = std::move(bc);
        }
        // Se nem libusb abriu, fica fechado (gracioso) — consumidores que
        // checam is_open() não regridem.
    }
}

BackchannelReader::~BackchannelReader() = default;

bool BackchannelReader::is_open() const noexcept {
    return device_path_valid_ || using_libusb();
}

void BackchannelReader::on_response(ResponseCallback cb) {
    callback_ = cb;
    if (libusb_) libusb_->on_response(std::move(cb));
}

int BackchannelReader::open_op() const {
    if (!device_path_valid_) return -1;
    return ::open(device_path_.c_str(), O_RDWR | O_NONBLOCK);
}

void BackchannelReader::close_op(int fd) {
    if (fd >= 0) {
        ::close(fd);
    }
}

bool BackchannelReader::send_query(std::string_view command) {
    if (libusb_) return libusb_->send_query(command);
    int fd = open_op();
    if (fd < 0) return false;
    std::string payload;
    payload += UEL;
    payload += "@PJL\r\n";
    payload += "@PJL ";
    payload += command;
    payload += "\r\n";
    payload += UEL;
    const auto written = ::write(fd, payload.data(), payload.size());
    close_op(fd);
    return written == static_cast<ssize_t>(payload.size());
}

void BackchannelReader::drain() {
    if (libusb_) { libusb_->drain(); return; }
    int fd = open_op();
    if (fd < 0) return;
    std::array<char, 4096> buf{};
    while (true) {
        const auto n = ::read(fd, buf.data(), buf.size());
        if (n <= 0) break;
        raw_buf_.append(buf.data(), static_cast<std::size_t>(n));
    }
    close_op(fd);
    (void)flush_responses();
}

std::size_t BackchannelReader::poll(std::chrono::milliseconds timeout) {
    if (libusb_) return libusb_->poll(timeout);
    int fd = open_op();
    if (fd < 0) return 0;

    auto deadline = std::chrono::steady_clock::now() + timeout;
    std::size_t total_responses = 0;

    while (true) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) break;
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - now);

        struct pollfd pfd{};
        pfd.fd = fd;
        pfd.events = POLLIN;
        const int prc = ::poll(&pfd, 1, static_cast<int>(remaining.count()));
        if (prc <= 0) break;
        if ((pfd.revents & POLLIN) == 0) break;

        std::array<char, 4096> buf{};
        const auto n = ::read(fd, buf.data(), buf.size());
        if (n <= 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
            break;
        }
        raw_buf_.append(buf.data(), static_cast<std::size_t>(n));
        // Pequena janela tail (300ms) para juntar bytes que cheguem no
        // mesmo burst antes de parsear.
        deadline = std::min(deadline, std::chrono::steady_clock::now()
                                          + std::chrono::milliseconds(300));
    }

    close_op(fd);
    total_responses += flush_responses();
    return total_responses;
}

std::size_t BackchannelReader::flush_responses() {
    if (raw_buf_.empty()) return 0;
    auto responses = PjlResponseParser::parse(raw_buf_);
    if (callback_) {
        for (const auto& r : responses) {
            callback_(r);
        }
    }
    raw_buf_.clear();
    return responses.size();
}
