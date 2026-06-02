#include "RasterDownscale.hpp"

namespace {

// Le o bit `idx` (MSB-first) de um buffer 1bpp. idx fora do buffer = 0.
inline std::uint8_t get_bit(const std::uint8_t* buf, std::size_t buf_bytes,
                            std::size_t idx) noexcept {
    const std::size_t byte = idx >> 3;
    if (byte >= buf_bytes) return 0;
    return static_cast<std::uint8_t>((buf[byte] >> (7 - (idx & 7))) & 1);
}

}  // namespace

namespace raster_downscale {

std::size_t largura_destino(std::size_t src_largura) noexcept {
    return (src_largura + 1) / 2;  // ceil
}

std::size_t altura_destino(std::size_t src_altura) noexcept {
    return src_altura / 2;  // floor (linha orfa descartada)
}

std::size_t bytes_por_linha_destino(std::size_t src_largura) noexcept {
    const std::size_t dst_w = largura_destino(src_largura);
    return (dst_w + 7) / 8;  // ceil(dst_w / 8)
}

ResultadoDecimacao decima_2x2_or(const std::vector<std::uint8_t>& origem,
                                 std::size_t src_largura,
                                 std::size_t src_altura,
                                 std::size_t src_bpl) {
    ResultadoDecimacao r;
    r.largura = largura_destino(src_largura);
    r.altura = altura_destino(src_altura);
    r.bytes_por_linha = bytes_por_linha_destino(src_largura);
    r.dados.assign(r.altura * r.bytes_por_linha, 0);

    if (r.altura == 0 || r.bytes_por_linha == 0) {
        return r;
    }

    // merged = OR vertical das duas linhas de origem (resolve vizinhanca
    // vertical numa passada byte-a-byte; depois reduz colunas por OR).
    std::vector<std::uint8_t> merged(src_bpl, 0);

    for (std::size_t i = 0; i < r.altura; ++i) {
        const std::size_t off0 = (2 * i) * src_bpl;
        const std::size_t off1 = (2 * i + 1) * src_bpl;  // sempre < altura: 2i+1 <= 2*dst_h-1 < src_h

        const std::uint8_t* l0 = origem.data() + off0;
        const std::uint8_t* l1 = origem.data() + off1;
        for (std::size_t b = 0; b < src_bpl; ++b) {
            merged[b] = static_cast<std::uint8_t>(l0[b] | l1[b]);
        }

        // Reduz horizontal: para cada pixel de destino j, OR dos bits 2j e 2j+1.
        std::uint8_t* dst_line = r.dados.data() + i * r.bytes_por_linha;
        for (std::size_t j = 0; j < r.largura; ++j) {
            const std::size_t col_l = 2 * j;
            const std::size_t col_r = 2 * j + 1;
            const std::uint8_t left = get_bit(merged.data(), src_bpl, col_l);
            const std::uint8_t right =
                (col_r < src_largura) ? get_bit(merged.data(), src_bpl, col_r) : 0;
            if (left | right) {
                dst_line[j >> 3] |= static_cast<std::uint8_t>(1 << (7 - (j & 7)));
            }
        }
    }

    return r;
}

}  // namespace raster_downscale
