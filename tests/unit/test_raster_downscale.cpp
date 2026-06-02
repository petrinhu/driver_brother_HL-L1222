#include "infra/encoders/RasterDownscale.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

using raster_downscale::altura_destino;
using raster_downscale::bytes_por_linha_destino;
using raster_downscale::decima_2x2_or;
using raster_downscale::largura_destino;

namespace {

// Helpers MSB-first (1 = preto, ver ADR-001).
std::uint8_t bit_at(const std::vector<std::uint8_t>& buf, std::size_t bpl,
                    std::size_t row, std::size_t col) {
    const std::size_t idx = row * bpl * 8 + col;
    const std::size_t byte = idx >> 3;
    if (byte >= buf.size()) return 0;
    return static_cast<std::uint8_t>((buf[byte] >> (7 - (col & 7))) & 1);
}

void set_pixel(std::vector<std::uint8_t>& buf, std::size_t bpl, std::size_t row,
               std::size_t col) {
    buf[row * bpl + (col >> 3)] |=
        static_cast<std::uint8_t>(1 << (7 - (col & 7)));
}

}  // namespace

// ============================================================
// Dimensoes de saida (ADR teste 7)
// ============================================================

TEST(RasterDownscaleDims, A4_600_to_300) {
    // A4 600 dpi: 4958 x 7016 (bpl=621 na fixture golden).
    EXPECT_EQ(largura_destino(4958), 2479U);   // ceil(4958/2)
    EXPECT_EQ(altura_destino(7016), 3508U);    // floor(7016/2)
    EXPECT_EQ(bytes_por_linha_destino(4958), 310U);  // ceil(2479/8)
}

TEST(RasterDownscaleDims, OddWidthCeil) {
    EXPECT_EQ(largura_destino(5), 3U);   // ceil(5/2)
    EXPECT_EQ(largura_destino(7), 4U);
    EXPECT_EQ(bytes_por_linha_destino(5), 1U);  // ceil(3/8)
}

TEST(RasterDownscaleDims, OddHeightFloor) {
    EXPECT_EQ(altura_destino(7), 3U);   // floor(7/2): ultima linha orfa cai
    EXPECT_EQ(altura_destino(1), 0U);
}

// ============================================================
// Kernel OR 2x2 (ADR testes 1-6)
// ============================================================

TEST(RasterDownscaleKernel, AllWhiteStaysWhite) {
    // 4x4 todo branco -> 2x2 todo branco.
    const std::size_t W = 4, H = 4, BPL = 1;
    std::vector<std::uint8_t> src(H * BPL, 0);
    auto r = decima_2x2_or(src, W, H, BPL);
    EXPECT_EQ(r.largura, 2U);
    EXPECT_EQ(r.altura, 2U);
    for (auto b : r.dados) EXPECT_EQ(b, 0U);
}

TEST(RasterDownscaleKernel, SingleBlackInEachPositionMakesBlack) {
    // Bloco 2x2 (origem 2x2 -> destino 1x1). Cada uma das 4 posicoes com 1
    // preto deve gerar 1 pixel preto (qualquer preto -> preto).
    for (int pos = 0; pos < 4; ++pos) {
        const std::size_t W = 2, H = 2, BPL = 1;
        std::vector<std::uint8_t> src(H * BPL, 0);
        const std::size_t row = static_cast<std::size_t>(pos / 2);
        const std::size_t col = static_cast<std::size_t>(pos % 2);
        set_pixel(src, BPL, row, col);
        auto r = decima_2x2_or(src, W, H, BPL);
        ASSERT_EQ(r.largura, 1U);
        ASSERT_EQ(r.altura, 1U);
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 0), 1U)
            << "posicao " << pos << " deveria virar preto";
    }
}

TEST(RasterDownscaleKernel, CheckerboardBecomesAllBlack) {
    // Xadrez 4x4: cada bloco 2x2 tem 2 pretos -> 2x2 tudo preto.
    const std::size_t W = 4, H = 4, BPL = 1;
    std::vector<std::uint8_t> src(H * BPL, 0);
    for (std::size_t row = 0; row < H; ++row) {
        for (std::size_t col = 0; col < W; ++col) {
            if ((row + col) % 2 == 0) set_pixel(src, BPL, row, col);
        }
    }
    auto r = decima_2x2_or(src, W, H, BPL);
    for (std::size_t row = 0; row < r.altura; ++row)
        for (std::size_t col = 0; col < r.largura; ++col)
            EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, row, col), 1U)
                << "(" << row << "," << col << ")";
}

TEST(RasterDownscaleKernel, ThinHorizontalLinePreserved) {
    // Linha fina horizontal de 1px (serifa). Origem 4 linhas, linha 1 toda
    // preta. Cada bloco 2x2 vertical inclui a linha preta -> nao some.
    const std::size_t W = 4, H = 4, BPL = 1;
    std::vector<std::uint8_t> src(H * BPL, 0);
    for (std::size_t col = 0; col < W; ++col) set_pixel(src, BPL, 1, col);
    auto r = decima_2x2_or(src, W, H, BPL);
    // Linha 0 do destino vem do par (0,1): a linha 1 preta -> destino preto.
    for (std::size_t col = 0; col < r.largura; ++col)
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, col), 1U);
    // Linha 1 do destino vem do par (2,3): ambas brancas -> branco.
    for (std::size_t col = 0; col < r.largura; ++col)
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 1, col), 0U);
}

TEST(RasterDownscaleKernel, ThinVerticalLinePreserved) {
    // Linha fina vertical de 1px na coluna 0. Cada bloco 2x2 horizontal que
    // contem a coluna 0 -> preto.
    const std::size_t W = 4, H = 4, BPL = 1;
    std::vector<std::uint8_t> src(H * BPL, 0);
    for (std::size_t row = 0; row < H; ++row) set_pixel(src, BPL, row, 0);
    auto r = decima_2x2_or(src, W, H, BPL);
    for (std::size_t row = 0; row < r.altura; ++row) {
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, row, 0), 1U);  // col 0 preserva
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, row, 1), 0U);  // resto branco
    }
}

TEST(RasterDownscaleKernel, OddWidthBorderPixel) {
    // Largura 3 (impar). Pixel preto na coluna 2 (borda). Destino tem col 1
    // = OR(col2, col3-fora) = preto.
    const std::size_t W = 3, H = 2, BPL = 1;
    std::vector<std::uint8_t> src(H * BPL, 0);
    set_pixel(src, BPL, 0, 2);
    auto r = decima_2x2_or(src, W, H, BPL);
    ASSERT_EQ(r.largura, 2U);  // ceil(3/2)
    ASSERT_EQ(r.altura, 1U);
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 0), 0U);  // cols 0,1 brancas
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 1), 1U);  // col 2 preta -> preto
}

TEST(RasterDownscaleKernel, OddHeightLastRowDropped) {
    // Altura 3 (impar). Linha 2 (orfa) toda preta deve ser DESCARTADA
    // (floor): destino tem 1 linha, vinda do par (0,1), ambas brancas.
    const std::size_t W = 2, H = 3, BPL = 1;
    std::vector<std::uint8_t> src(H * BPL, 0);
    for (std::size_t col = 0; col < W; ++col) set_pixel(src, BPL, 2, col);
    auto r = decima_2x2_or(src, W, H, BPL);
    ASSERT_EQ(r.altura, 1U);  // floor(3/2)
    for (std::size_t col = 0; col < r.largura; ++col)
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, col), 0U)
            << "linha orfa nao deveria aparecer";
}

TEST(RasterDownscaleKernel, MultiByteWidthDecimation) {
    // Largura 16 (2 bytes), altura 2. Pretos espalhados em colunas que caem
    // em destinos distintos: col 0 (-> dst 0), col 9 (-> dst 4), col 15
    // (-> dst 7).
    const std::size_t W = 16, H = 2, BPL = 2;
    std::vector<std::uint8_t> src(H * BPL, 0);
    set_pixel(src, BPL, 0, 0);
    set_pixel(src, BPL, 1, 9);
    set_pixel(src, BPL, 0, 15);
    auto r = decima_2x2_or(src, W, H, BPL);
    ASSERT_EQ(r.largura, 8U);
    ASSERT_EQ(r.altura, 1U);
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 0), 1U);  // col 0
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 4), 1U);  // col 9 -> dst 4
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 7), 1U);  // col 15 -> dst 7
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 1), 0U);
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 2), 0U);
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 3), 0U);
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 5), 0U);
    EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, 6), 0U);
}

TEST(RasterDownscaleKernel, BplWiderThanWidthIgnoresPaddingBits) {
    // bpl=2 (16 bits) mas W=10 (largura real). Bits 10..15 sao padding e
    // NAO podem influenciar a saida (dst_w = ceil(10/2) = 5).
    const std::size_t W = 10, H = 2, BPL = 2;
    std::vector<std::uint8_t> src(H * BPL, 0);
    set_pixel(src, BPL, 0, 12);  // padding bit, fora de W -> ignorado
    auto r = decima_2x2_or(src, W, H, BPL);
    ASSERT_EQ(r.largura, 5U);
    for (std::size_t col = 0; col < r.largura; ++col)
        EXPECT_EQ(bit_at(r.dados, r.bytes_por_linha, 0, col), 0U)
            << "padding bit (col 12, fora de W=10) vazou para dst col " << col;
}
