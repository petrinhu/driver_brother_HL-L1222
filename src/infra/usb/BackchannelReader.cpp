#include "BackchannelReader.hpp"
#include "PjlResponseParser.hpp"

#include <fcntl.h>
#include <poll.h>
#include <sys/select.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>

namespace {

constexpr const char* UEL = "\x1B%-12345X";

}  // namespace

BackchannelReader::BackchannelReader(const std::string& device_path) {
    fd_ = ::open(device_path.c_str(), O_RDWR | O_NONBLOCK);
    // fd_ < 0 = open failed; is_open() retorna false.
}

BackchannelReader::~BackchannelReader() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

bool BackchannelReader::send_query(std::string_view command) {
    if (fd_ < 0) return false;
    std::string payload;
    payload += UEL;
    payload += "@PJL\r\n";
    payload += "@PJL ";
    payload += command;
    payload += "\r\n";
    payload += UEL;
    const auto written = ::write(fd_, payload.data(), payload.size());
    return written == static_cast<ssize_t>(payload.size());
}

void BackchannelReader::drain() {
    if (fd_ < 0) return;
    std::array<char, 4096> buf{};
    while (true) {
        const auto n = ::read(fd_, buf.data(), buf.size());
        if (n <= 0) break;
        raw_buf_.append(buf.data(), static_cast<std::size_t>(n));
    }
    (void)flush_responses();
}

std::size_t BackchannelReader::poll(std::chrono::milliseconds timeout) {
    if (fd_ < 0) return 0;

    auto deadline = std::chrono::steady_clock::now() + timeout;
    std::size_t total_responses = 0;

    while (true) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) break;
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - now);

        struct pollfd pfd{};
        pfd.fd = fd_;
        pfd.events = POLLIN;
        const int prc = ::poll(&pfd, 1, static_cast<int>(remaining.count()));
        if (prc <= 0) break;
        if ((pfd.revents & POLLIN) == 0) break;

        std::array<char, 4096> buf{};
        const auto n = ::read(fd_, buf.data(), buf.size());
        if (n <= 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
            break;
        }
        raw_buf_.append(buf.data(), static_cast<std::size_t>(n));
        // Pequena janela tail (200ms) para juntar bytes que cheguem no
        // mesmo burst antes de parsear.
        deadline = std::min(deadline, std::chrono::steady_clock::now()
                                          + std::chrono::milliseconds(300));
    }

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
