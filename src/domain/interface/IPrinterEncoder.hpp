#ifndef IPRINTER_ENCODER_HPP
#define IPRINTER_ENCODER_HPP

#include "../entities/PrintJob.hpp"
#include <vector>

class IPrinterEncoder {
public:
    virtual ~IPrinterEncoder() = default;
    [[nodiscard]] virtual std::vector<uint8_t> encode(const PrintJob& job) = 0;
    [[nodiscard]] virtual std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) = 0;
};

#endif // IPRINTER_ENCODER_HPP
