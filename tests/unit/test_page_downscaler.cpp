#include "infra/encoders/BrotherBlockEncoder.hpp"
#include "infra/encoders/PageDownscaler.hpp"
#include "infra/encoders/RasterDownscale.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace {

// Raster A4 600 dpi 1bpp esparso (texto leve): poucas linhas com poucos
// pixels pretos, resto branco. Footprint comprimido bem abaixo de 900 KB.
std::vector<std::uint8_t> raster_esparso(std::size_t bpl, std::size_t altura) {
    std::vector<std::uint8_t> r(bpl * altura, 0);
    // 1 pixel preto a cada 50 linhas (simula texto raro).
    for (std::size_t i = 0; i < altura; i += 50) {
        r[i * bpl] = 0x80;  // bit mais a esquerda
    }
    return r;
}

// Raster denso: alterna bytes pretos para gerar muitos comandos Mode9 e
// estourar o limiar (worst-case de compressao, ruido espacial).
std::vector<std::uint8_t> raster_denso(std::size_t bpl, std::size_t altura) {
    std::vector<std::uint8_t> r(bpl * altura, 0);
    for (std::size_t i = 0; i < altura; ++i) {
        for (std::size_t b = 0; b < bpl; ++b) {
            // Padrao que muda por linha e por coluna: pessimo para RLE/delta.
            r[i * bpl + b] = static_cast<std::uint8_t>(((i * 31 + b * 17) & 0xFF));
        }
    }
    return r;
}

std::vector<std::uint8_t> load_fixture(const std::string& rel) {
    // Testes rodam a partir de build/ (CI: ./build/test_*). Tenta caminhos.
    for (const std::string base : {std::string("../"), std::string("./"),
                                   std::string("")}) {
        std::ifstream f(base + rel, std::ios::binary);
        if (f) {
            return std::vector<std::uint8_t>(
                (std::istreambuf_iterator<char>(f)),
                std::istreambuf_iterator<char>());
        }
    }
    return {};
}

// Re-encoda um raster com cfg.resolution dada, devolvendo o stream completo.
std::vector<std::uint8_t> encode_full(const std::vector<std::uint8_t>& raster,
                                      std::size_t bpl, std::size_t altura,
                                      std::uint16_t resolucao) {
    JobConfig cfg;
    cfg.resolution = resolucao;
    BrotherBlockEncoder enc(bpl, cfg, 128);
    std::vector<std::uint8_t> out;
    auto b = enc.begin_stream();
    out.insert(out.end(), b.begin(), b.end());
    std::vector<std::uint8_t> linha(bpl, 0);
    for (std::size_t i = 0; i < altura; ++i) {
        for (std::size_t k = 0; k < bpl; ++k) linha[k] = raster[i * bpl + k];
        auto body = enc.process_chunk(linha);
        out.insert(out.end(), body.begin(), body.end());
    }
    auto e = enc.end_stream();
    out.insert(out.end(), e.begin(), e.end());
    return out;
}

}  // namespace

// ============================================================
// Estimador / decisao (ADR testes 8-12)
// ============================================================

TEST(PageDownscalerTest, SparsePageStaysAt600) {
    const std::size_t BPL = 621, H = 7016;  // A4 600 dpi (dims fixture golden)
    auto r = raster_esparso(BPL, H);
    PageDownscaler ds;
    auto d = ds.decide(r, 4958, H, BPL, JobConfig{});
    EXPECT_FALSE(d.decimou);
    EXPECT_EQ(d.resolucao, 600);
    EXPECT_EQ(d.largura, 4958U);
    EXPECT_EQ(d.altura, H);
    EXPECT_EQ(d.bytes_por_linha, BPL);
    EXPECT_LT(d.footprint_600, ds.limiar());
}

TEST(PageDownscalerTest, DensePageFallsTo300) {
    const std::size_t BPL = 621, H = 7016;
    auto r = raster_denso(BPL, H);
    PageDownscaler ds;
    auto d = ds.decide(r, 4958, H, BPL, JobConfig{});
    EXPECT_TRUE(d.decimou);
    EXPECT_EQ(d.resolucao, 300);
    EXPECT_EQ(d.largura, raster_downscale::largura_destino(4958));   // 2479
    EXPECT_EQ(d.altura, raster_downscale::altura_destino(H));        // 3508
    EXPECT_EQ(d.bytes_por_linha,
              raster_downscale::bytes_por_linha_destino(4958));      // 310
    EXPECT_GT(d.footprint_600, ds.limiar());
    // Raster decimado tem o tamanho coerente com as novas dimensoes.
    EXPECT_EQ(d.raster.size(), d.bytes_por_linha * d.altura);
}

TEST(PageDownscalerTest, ThresholdBoundaryIsConfigurable) {
    const std::size_t BPL = 621, H = 7016;
    auto r = raster_esparso(BPL, H);
    // Limiar minusculo (1 byte) forca downscale ate da pagina esparsa.
    PageDownscaler ds(1);
    auto d = ds.decide(r, 4958, H, BPL, JobConfig{});
    EXPECT_TRUE(d.decimou);
    EXPECT_EQ(d.resolucao, 300);
}

TEST(PageDownscalerTest, SparsePageReusesRasterBitExact) {
    // Reaproveitamento (ADR teste 10): no caminho 600 dpi o raster final e
    // identico ao de entrada (sem alteracao). A escrita re-encoda esse raster
    // com cfg.resolution=600 -> o stream final E o stream medido.
    const std::size_t BPL = 64, H = 256;
    auto r = raster_esparso(BPL, H);
    PageDownscaler ds;
    auto d = ds.decide(r, 512, H, BPL, JobConfig{});
    ASSERT_FALSE(d.decimou);
    ASSERT_EQ(d.raster.size(), r.size());
    EXPECT_EQ(d.raster, r);
    // E o stream re-encodado a 600 do raster devolvido bate com o footprint
    // medido (mesma config, mesma entrada -> determinismo, sem re-encode novo).
    auto stream = encode_full(d.raster, d.bytes_por_linha, d.altura, 600);
    EXPECT_EQ(stream.size(), d.footprint_600);
}

// ============================================================
// Invariancia golden (ADR teste 15)
// ============================================================

TEST(PageDownscalerTest, GoldenSparseRasterStaysAt600ByteExact) {
    // Fixture real: tests/fixtures/golden/hello_raster.bit (621x7016, ~11 KB
    // comprimido). Deve permanecer a 600 dpi, raster intacto, e o stream
    // re-encodado deve ser bit-a-bit identico ao stream pre-downscale
    // (mesmo encoder, cfg.resolution=600, PCL &u600D/*t600R intactos).
    auto golden = load_fixture("tests/fixtures/golden/hello_raster.bit");
    if (golden.empty()) {
        GTEST_SKIP() << "fixture hello_raster.bit ausente; pulando invariancia";
    }
    const std::size_t BPL = 621;
    ASSERT_EQ(golden.size() % BPL, 0U);
    const std::size_t H = golden.size() / BPL;

    PageDownscaler ds;
    auto d = ds.decide(golden, 4958, H, BPL, JobConfig{});
    ASSERT_FALSE(d.decimou) << "pagina esparsa NAO deveria cair para 300";
    EXPECT_EQ(d.resolucao, 600);
    EXPECT_EQ(d.raster, golden);  // raster intacto

    // Stream a partir do raster devolvido == stream a partir do raster original
    // (invariancia: a refatoracao buffer-then-decide nao alterou nenhum byte).
    auto via_decisao = encode_full(d.raster, BPL, H, 600);
    auto via_original = encode_full(golden, BPL, H, 600);
    EXPECT_EQ(via_decisao, via_original);
    EXPECT_EQ(via_decisao.size(), d.footprint_600);
}
