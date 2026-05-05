#ifndef BROTHER_L1222_ENCODER_HPP
#define BROTHER_L1222_ENCODER_HPP

#include "../../domain/interface/IPrinterEncoder.hpp"
#include <string>
#include <vector>
#include <optional>

class BrotherL1222Encoder : public IPrinterEncoder {
public:
    [[nodiscard]] std::vector<uint8_t> encode(const PrintJob& job) override;
    [[nodiscard]] std::vector<uint8_t> begin_stream() override;
    [[nodiscard]] std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) override;
    [[nodiscard]] std::vector<uint8_t> end_stream() override;

private:
    const std::string PJL_HEADER = "\x1B%-12345X@PJL JOB NAME=\"DRV_JOB\"\n@PJL ENTER LANGUAGE=PCL\n";
    const std::string PJL_FOOTER = "\x1B%-12345X";
    std::vector<uint8_t> wrap_pjl(const std::vector<uint8_t>& raster_data);
    
    std::optional<uint8_t> last_byte_;
    uint8_t count_ = 0;
};

#endif // BROTHER_L1222_ENCODER_HPP
