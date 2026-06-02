#include "PageDownscaler.hpp"

#include "BrotherBlockEncoder.hpp"
#include "RasterDownscale.hpp"

#include <algorithm>
#include <utility>

namespace {

void append(std::vector<std::uint8_t>& dst, const std::vector<std::uint8_t>& src) {
    dst.insert(dst.end(), src.begin(), src.end());
}

}  // namespace

std::vector<std::uint8_t>
PageDownscaler::encode_pagina_memoria(const std::vector<std::uint8_t>& raster,
                                      std::size_t bpl, std::size_t altura,
                                      const JobConfig& cfg,
                                      std::size_t lines_per_band) {
    BrotherBlockEncoder enc(bpl, cfg, lines_per_band);
    std::vector<std::uint8_t> out;
    append(out, enc.begin_stream());

    std::vector<std::uint8_t> linha(bpl, 0);
    for (std::size_t i = 0; i < altura; ++i) {
        const std::size_t off = i * bpl;
        // Copia a linha do buffer da pagina (defensivo: clampa ao buffer).
        const std::size_t avail =
            (off < raster.size()) ? (raster.size() - off) : 0;
        const std::size_t n = (avail < bpl) ? avail : bpl;
        std::fill(linha.begin(), linha.end(), 0);
        for (std::size_t b = 0; b < n; ++b) linha[b] = raster[off + b];
        append(out, enc.process_chunk(linha));
    }
    append(out, enc.end_stream());
    return out;
}

DecisaoPagina PageDownscaler::decide(const std::vector<std::uint8_t>& pagina,
                                     std::size_t largura,
                                     std::size_t altura,
                                     std::size_t src_bpl,
                                     const JobConfig& cfg,
                                     std::size_t lines_per_band) const {
    DecisaoPagina d;

    // 1. Encode-to-memory a 600 dpi e mede o footprint comprimido real.
    JobConfig cfg600 = cfg;
    cfg600.resolution = 600;
    const auto stream600 =
        encode_pagina_memoria(pagina, src_bpl, altura, cfg600, lines_per_band);
    d.footprint_600 = stream600.size();

    // 2. Decisao pelo limiar.
    if (d.footprint_600 <= limiar_bytes_) {
        // Caminho feliz: cabe a 600 dpi. Stream ja medido = stream final
        // (sem double-encode). Devolvemos o raster intacto (a escrita usa o
        // mesmo encoder com cfg.resolution = 600 -> bytes identicos ao golden).
        d.decimou = false;
        d.resolucao = 600;
        d.largura = largura;
        d.altura = altura;
        d.bytes_por_linha = src_bpl;
        d.raster.assign(pagina.begin(),
                        pagina.begin()
                            + static_cast<std::ptrdiff_t>(
                                  std::min(pagina.size(), altura * src_bpl)));
        return d;
    }

    // 3. Pagina densa: decima 2x2 OR e cai para 300 dpi.
    auto dec = raster_downscale::decima_2x2_or(pagina, largura, altura, src_bpl);
    d.decimou = true;
    d.resolucao = 300;
    d.largura = dec.largura;
    d.altura = dec.altura;
    d.bytes_por_linha = dec.bytes_por_linha;
    d.raster = std::move(dec.dados);
    return d;
}
