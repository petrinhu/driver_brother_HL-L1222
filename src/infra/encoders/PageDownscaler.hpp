#ifndef PAGE_DOWNSCALER_HPP
#define PAGE_DOWNSCALER_HPP

#include "../../domain/entities/JobConfig.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

// Decisao adaptativa de resolucao por pagina (MEM.3.1). Estima o footprint
// COMPRIMIDO de uma pagina A4 600 dpi 1bpp via encode-to-memory; se exceder o
// limiar (~900 KB), decima 2x2 OR para 300 dpi e re-encoda. Ver ADR-001
// (docs/adr/ADR-001-downscale-adaptativo-memory-full.md).
//
// Estrategia de footprint (ADR opcao b, com reaproveitamento): roda o
// BrotherBlockEncoder sobre a pagina bufferizada e mede os bytes reais do
// stream (o numero que de fato vai para a impressora). No caminho feliz
// (pagina esparsa, footprint <= limiar) o stream 600 dpi medido E o stream
// final escrito: ZERO double-encode. Double-encode so ocorre na pagina densa
// (encoda 600 -> mede > limiar -> decima -> encoda 300 sobre 1/4 dos pixels).
//
// O footprint medido inclui begin_stream + bands + end_stream de UMA pagina
// isolada. E uma aproximacao conservadora do working-set de framebuffer da
// impressora (cujo limite real e ~1 MB de RAM); o limiar agressivo ~900 KB
// maximiza paginas em 600 dpi e a rede de seguranca MEM.3.2 captura a pagina
// extrema que ainda estoure.

// Limiar default sobre o footprint comprimido estimado (bytes). Acima disso a
// pagina cai para 300 dpi. Override via env BR_DOWNSCALE_LIMIT_BYTES no filtro.
constexpr std::size_t LIMIAR_DOWNSCALE_BYTES = 900 * 1024;  // ~900 KB

// Mensagem de log do fallback (CUPS stderr). Sem em-dash (regra do projeto).
constexpr const char* MSG_FALLBACK_DOWNSCALE =
    "fallback 600->300 dpi (pagina densa, limite de RAM)";

// Resultado da decisao por pagina.
struct DecisaoPagina {
    bool decimou = false;            // true -> caiu para 300 dpi
    std::uint16_t resolucao = 600;   // 600 ou 300
    std::size_t largura = 0;         // dimensoes finais (px)
    std::size_t altura = 0;
    std::size_t bytes_por_linha = 0; // bpl final
    std::size_t footprint_600 = 0;   // bytes medidos do encode 600 (diagnostico)
    // Raster final (1bpp) que deve ser alimentado ao encoder de escrita.
    // No caminho 600 dpi e o proprio buffer de entrada (copiado);
    // no caminho 300 dpi e o raster decimado.
    std::vector<std::uint8_t> raster;
};

class PageDownscaler {
public:
    explicit PageDownscaler(std::size_t limiar_bytes = LIMIAR_DOWNSCALE_BYTES)
        : limiar_bytes_(limiar_bytes) {}

    // Decide a resolucao da pagina. `pagina` e o raster 600 dpi bufferizado
    // (>= altura * src_bpl bytes). `cfg` e a config base do job (NAO mutada;
    // a resolucao final vai em DecisaoPagina.resolucao). `lines_per_band`
    // espelha o usado na escrita (footprint coerente com o stream real).
    [[nodiscard]] DecisaoPagina decide(const std::vector<std::uint8_t>& pagina,
                                       std::size_t largura,
                                       std::size_t altura,
                                       std::size_t src_bpl,
                                       const JobConfig& cfg,
                                       std::size_t lines_per_band = 128) const;

    [[nodiscard]] std::size_t limiar() const noexcept { return limiar_bytes_; }

private:
    std::size_t limiar_bytes_;

    // Encode-to-memory de UMA pagina: begin + bands + end num unico buffer.
    [[nodiscard]] static std::vector<std::uint8_t>
    encode_pagina_memoria(const std::vector<std::uint8_t>& raster,
                          std::size_t bpl, std::size_t altura,
                          const JobConfig& cfg, std::size_t lines_per_band);
};

#endif  // PAGE_DOWNSCALER_HPP
