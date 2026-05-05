#ifndef IPRINTER_ENCODER_HPP
#define IPRINTER_ENCODER_HPP

#include "../entities/PrintJob.hpp"
#include <vector>

class IPrinterEncoder {
public:
    IPrinterEncoder() = default;
    virtual ~IPrinterEncoder() = default;
    IPrinterEncoder(const IPrinterEncoder&) = delete;
    IPrinterEncoder& operator=(const IPrinterEncoder&) = delete;
    IPrinterEncoder(IPrinterEncoder&&) = delete;
    IPrinterEncoder& operator=(IPrinterEncoder&&) = delete;

    [[nodiscard]] virtual std::vector<uint8_t> encode(const PrintJob& job) = 0;
    [[nodiscard]] virtual std::vector<uint8_t> begin_stream() = 0;
    [[nodiscard]] virtual std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) = 0;
    [[nodiscard]] virtual std::vector<uint8_t> end_stream() = 0;
};

#endif // IPRINTER_ENCODER_HPP
