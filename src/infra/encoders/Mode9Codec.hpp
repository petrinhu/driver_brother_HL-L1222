#ifndef MODE9_CODEC_HPP
#define MODE9_CODEC_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// PCL Compression Mode 9 / Brother BrMode1030.
// Spec byte-exata em docs/research/mode9_decompiled.md.
//
// Cada linha de raster é codificada como sequência de comandos delta
// sobre uma "seed" (linha anterior). Primeira linha do job recebe seed
// vazio (zeros).
//
// Layout output:
//     [count_byte][cmd_1][cmd_2]...[cmd_K]   (K <= 252)
//
// Cada comando:
//     [control_byte][off_overflow*][cnt_overflow*][data...]
//
// Control byte:
//     bit 7 = 1 -> REPLACE: 0x80 | (off<<5) | (cnt-2)  (off<=3, cnt<=32 inline)
//     bit 7 = 0 -> INSERT:  0x00 | (off<<3) | (cnt-1)  (off<=15, cnt<=8 inline)
class Mode9Codec {
public:
    static constexpr std::size_t MAX_COMMANDS_PER_LINE = 252;  // 0xFC

    [[nodiscard]] static std::vector<std::uint8_t>
    encode_line(std::span<const std::uint8_t> source,
                std::span<const std::uint8_t> seed);

    [[nodiscard]] static std::vector<std::uint8_t>
    decode_line(std::span<const std::uint8_t> encoded,
                std::span<const std::uint8_t> seed,
                std::size_t expected_length);
};

#endif
