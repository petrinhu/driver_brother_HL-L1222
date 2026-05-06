#ifndef MODE9_PCL_ENCODER_HPP
#define MODE9_PCL_ENCODER_HPP

#include "../../domain/interface/IPrinterEncoder.hpp"

#include <cstdint>
#include <vector>

// Encoder PJL+PCL+Mode9 para Brother HL-L1222.
//
// Output stream:
//   \x1B%-12345X
//   @PJL JOB NAME="DRV_JOB"\n
//   @PJL SET RESOLUTION=600\n
//   @PJL ENTER LANGUAGE=PCL\n
//   \x1BE                         (PCL reset)
//   \x1B&u600D                    (units 600 dpi)
//   \x1B&l26A                     (paper A4)
//   \x1B*t600R                    (raster resolution)
//   \x1B*r0F                      (raster orientation 0)
//   \x1B*r<W>S                    (source raster width in pixels)
//   \x1B*b9M                      (compression Mode 9)
//   \x1B*r1A                      (start raster, current X)
//   per linha (line_bytes_): \x1B*b<N>W<Mode9 compressed bytes>
//   \x1B*rC                       (end raster)
//   \x1BE                         (PCL reset)
//   \x1B%-12345X
//
// Buffer interno acumula chunks até completar line_bytes_; só então emite
// a row command. Linha parcial em end_stream é zero-padded e flushada.
class Mode9PclEncoder : public IPrinterEncoder {
public:
    explicit Mode9PclEncoder(std::size_t line_bytes,
                             std::uint16_t resolution_dpi = 600,
                             std::uint8_t pcl_paper_size = 26);

    [[nodiscard]] std::vector<std::uint8_t> encode(const PrintJob& job) override;
    [[nodiscard]] std::vector<std::uint8_t> begin_stream() override;
    [[nodiscard]] std::vector<std::uint8_t>
    process_chunk(const std::vector<std::uint8_t>& chunk) override;
    [[nodiscard]] std::vector<std::uint8_t> end_stream() override;

private:
    std::size_t line_bytes_;
    std::uint16_t resolution_dpi_;
    std::uint8_t pcl_paper_size_;
    std::vector<std::uint8_t> buffer_;
    std::vector<std::uint8_t> seed_;

    [[nodiscard]] std::vector<std::uint8_t>
    encode_line_to_pcl(const std::vector<std::uint8_t>& source);
};

#endif  // MODE9_PCL_ENCODER_HPP
