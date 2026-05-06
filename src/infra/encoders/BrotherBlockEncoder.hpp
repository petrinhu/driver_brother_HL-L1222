#ifndef BROTHER_BLOCK_ENCODER_HPP
#define BROTHER_BLOCK_ENCODER_HPP

#include "../../domain/entities/JobConfig.hpp"
#include "../../domain/interface/IPrinterEncoder.hpp"

#include <cstdint>
#include <string>
#include <vector>

// Brother HL-L1222 raster encoder em formato proprietário decifrado a
// partir de captura USB do driver oficial (vide
// `tests/fixtures/usb/brother_official_print.bin`).
//
// Layout output:
//
//   \x1B%-12345X
//   @PJL\n
//   @PJL JOB NAME="..."\n
//   @PJL SET RESOLUTION = 600\n
//   @PJL SET ECONOMODE = OFF\n
//   @PJL SET SOURCETRAY = TRAY1\n
//   @PJL SET MEDIATYPE = REGULAR\n
//   @PJL SET ORIENTATION = PORTRAIT\n
//   @PJL ENTER LANGUAGE = PCL\n
//   \x1BE                       PCL reset
//   \x1B&l26a6d1E                Combined: paper A4 + linespacing + perf skip
//   \x1B&l1001H                  Paper source 1001 (Brother)
//   \x1B&u600D                   Unit of measure 600 dpi
//   \x1B*t600R                   Raster resolution 600
//   \x1B&l1X                     Copies = 1
//   \x1B&l0S                     Simplex
//   \x1B*b1030m                  Brother compression mode 1030
//
//   <bands>                      cada band = <N>w\x00<L><line1><line2>...<lineL>
//                                 N = sum(line_size_i) + 2  (inclui \x00 e L)
//                                 L = lines per band (default 0x80 = 128)
//
//   1030M\x0C                    End raster + form feed (page eject)
//   \x1B%-12345X
//   @PJL EOJ NAME="..."\n
//   \x1B%-12345X
//
// Cada linha encoded via Mode9Codec:
//   - all-zeros source = 1 byte 0xFF (sentinel)
//   - first line in band = self-encoded (seed=zeros) com count_byte
//   - subsequent lines = delta-encoded contra seed=linha anterior
class BrotherBlockEncoder : public IPrinterEncoder {
public:
    // Construtor minimal (compatibilidade): só line_bytes e job_name.
    explicit BrotherBlockEncoder(std::size_t line_bytes,
                                 std::string job_name = "DRV_JOB",
                                 std::size_t lines_per_band = 128);

    // Construtor completo: aceita JobConfig com todos os comandos PJL SET.
    BrotherBlockEncoder(std::size_t line_bytes,
                        JobConfig config,
                        std::size_t lines_per_band);

    [[nodiscard]] std::vector<std::uint8_t> encode(const PrintJob& job) override;
    [[nodiscard]] std::vector<std::uint8_t> begin_stream() override;
    [[nodiscard]] std::vector<std::uint8_t>
    process_chunk(const std::vector<std::uint8_t>& chunk) override;
    [[nodiscard]] std::vector<std::uint8_t> end_stream() override;

    // Boundary entre páginas dentro do mesmo PJL JOB. Emite:
    //   - flush band parcial pendente
    //   - 1030M\x0C        (end raster + form feed = ejeta página)
    //   - \x1B*b1030m      (reabre compression para próxima página)
    // Reset do seed para zeros (próxima página começa fresh).
    // Chamar ENTRE páginas, não no início ou fim.
    [[nodiscard]] std::vector<std::uint8_t> page_break();

private:
    std::size_t line_bytes_;
    JobConfig config_;
    std::size_t lines_per_band_;

    std::vector<std::uint8_t> chunk_buffer_;
    std::vector<std::vector<std::uint8_t>> band_;  // encoded lines (post-Mode9)
    std::vector<std::uint8_t> seed_;
    bool started_band_ = false;

    [[nodiscard]] std::vector<std::uint8_t> consume_complete_lines();
    [[nodiscard]] std::vector<std::uint8_t> flush_band();
    [[nodiscard]] std::vector<std::uint8_t>
    encode_one_line(const std::vector<std::uint8_t>& source);
};

#endif  // BROTHER_BLOCK_ENCODER_HPP
