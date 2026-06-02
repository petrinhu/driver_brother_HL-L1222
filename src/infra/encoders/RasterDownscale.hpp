#ifndef RASTER_DOWNSCALE_HPP
#define RASTER_DOWNSCALE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

// Decimacao adaptativa 600 -> 300 dpi para contornar MEMORY FULL (CODE=30016)
// no firmware de 1 MB da Brother HL-L1222. Ver ADR-001
// (docs/adr/ADR-001-downscale-adaptativo-memory-full.md), tarefa MEM.3.1.
//
// Raster de entrada e 1bpp, bits MSB-first dentro de cada byte (bit 7 = pixel
// mais a esquerda), `src_bpl` bytes por linha.
//
// POLARIDADE (confirmada empiricamente contra tests/fixtures/golden/
// hello_raster.bit, ver tambem ResultadoDecimacao): 1 = preto (toner),
// 0 = branco (fundo). A pagina "hello" (texto esparso) tem 0.74% de bits 1,
// 99.26% de bits 0, e 6557/7016 linhas 100% zero. O Mode9Codec corrobora:
// linha 100% zeros vira sentinela 0xFF (linha em branco). Logo o kernel de
// preservacao de traco e OR (qualquer um dos 4 pixels preto -> preto). Se a
// polaridade fosse invertida, o kernel correto seria AND; nao e o caso.

// Resultado da decimacao 2x2: raster 1bpp em meia resolucao + suas dimensoes.
struct ResultadoDecimacao {
    std::vector<std::uint8_t> dados;  // dst_h linhas de dst_bpl bytes
    std::size_t largura = 0;          // dst_w = ceil(src_w / 2)
    std::size_t altura = 0;           // dst_h = floor(src_h / 2)
    std::size_t bytes_por_linha = 0;  // dst_bpl = ceil(dst_w / 8)
};

namespace raster_downscale {

// Dimensoes de saida para uma decimacao 2x2 de (src_largura x src_altura).
// dst_largura = ceil(src_largura / 2); dst_altura = floor(src_altura / 2);
// dst_bpl = ceil(dst_largura / 8). Funcoes puras (uso em teste e no filtro).
[[nodiscard]] std::size_t largura_destino(std::size_t src_largura) noexcept;
[[nodiscard]] std::size_t altura_destino(std::size_t src_altura) noexcept;
[[nodiscard]] std::size_t bytes_por_linha_destino(std::size_t src_largura) noexcept;

// Decimacao 2x2 OR (1=preto). Cada bloco 2x2 do raster de origem vira 1 pixel
// de destino; o pixel de saida e preto se QUALQUER um dos 4 for preto (preserva
// traco fino: serifa, linha de tabela).
//
// Pre: `origem` tem ao menos `src_altura * src_bpl` bytes e
//      `src_bpl >= ceil(src_largura / 8)`.
// Largura impar: o ultimo pixel de destino faz OR de 2j com um 2j+1 fora de W
//      (tratado como 0). Altura impar: a ultima linha de origem orfa e
//      descartada (dst_altura = floor(src_altura / 2)); perda de 1/600 pol no
//      rodape, irrelevante. Ver ADR-001 secao "Algoritmo de decimacao".
[[nodiscard]] ResultadoDecimacao decima_2x2_or(
    const std::vector<std::uint8_t>& origem,
    std::size_t src_largura,
    std::size_t src_altura,
    std::size_t src_bpl);

}  // namespace raster_downscale

#endif  // RASTER_DOWNSCALE_HPP
