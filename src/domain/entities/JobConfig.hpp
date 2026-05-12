#ifndef JOB_CONFIG_HPP
#define JOB_CONFIG_HPP

#include <cstdint>
#include <optional>
#include <string>

// Configuração de um job de impressão Brother HL-L1222 — mapeada 1:1 nos
// comandos `@PJL SET ...` aceitos pelo firmware (vide `docs/HARDWARE_SPEC.md`
// §"Comandos PJL aceitos" e captura ground-truth em
// `tests/fixtures/usb/brother_official_print.bin`).
//
// Campos `std::optional<T>` permitem omitir comandos individuais; o encoder
// só emite o `@PJL SET` correspondente quando o campo está preenchido.
// `BrotherBlockEncoder` recebe `JobConfig` no construtor; defaults cobrem
// um job básico A4 600 dpi mono.
struct JobConfig {
    // Identificação do job (usado em @PJL JOB NAME e @PJL EOJ NAME)
    std::string job_name = "DRV_JOB";

    // Quantidade de cópias (1..999). Default 1.
    std::optional<std::uint16_t> copies;

    // Resolução (300 ou 600 dpi).
    std::optional<std::uint16_t> resolution;

    // Tamanho de papel: A4, LETTER, LEGAL, EXECUTIVE, FOLIO, A5, B5, ...
    std::optional<std::string> paper;

    // Tipo de mídia: REGULAR, THIN, THICK, THICK2, RECYCLED, ENVELOPES,
    // ENVTHIN, ENVTHICK.
    std::optional<std::string> media_type;

    // Gramatura do papel (g/m^2). Brother HL-L1222 spec: 65-163 g/m^2.
    // Bucket mapeado para PJL: 65-75 light, 75-90 standard, 90-105 mid,
    // 105-163 heavy. Influencia velocidade alimentação + fuser temp.
    std::optional<std::uint16_t> media_weight;

    // Bandeja: AUTO, TRAY1, MPTRAY, MANUAL.
    std::optional<std::string> source_tray;

    // Orientação: PORTRAIT, LANDSCAPE.
    std::optional<std::string> orientation;

    // Modo economia de toner (ON/OFF).
    std::optional<bool> economode;

    // High-quality mode (ON/OFF).
    std::optional<bool> hqm_mode;

    // Velocidade de alimentação papel: FULL ou HALF (papel pesado).
    std::optional<std::string> paper_feed_speed;

    // Margem direita em dots.
    std::optional<std::uint32_t> right_margin;

    // PageProtect: AUTO ou OFF.
    std::optional<std::string> page_protect;

    // Output bin: AUTO/UPPER/...
    std::optional<std::string> out_bin;

    // String code set (default UTF8).
    std::optional<std::string> string_code_set;

    // Sleep N ou "PrinterDefault" — emitido como @PJL SET AUTOSLEEP=N.
    // Quando 0, omite o SET (mantém valor anterior do firmware).
    std::optional<std::uint32_t> auto_sleep;
    std::optional<std::uint32_t> timeout_sleep;

    // Metadata @PJL JOBSETTINGLOG DRIVER + @PJL PRINTLOG ITEM
    std::optional<std::string> driver_id;
    std::optional<std::string> login_user;
    std::optional<std::string> nodename;

    // PRINTLOG metadata (E11.5 — paridade com Brother CUPS oficial):
    //   @PJL PRINTLOG ITEM = 1,PRINTER
    //   @PJL PRINTLOG ITEM = 2,Wed,06 May 2026 09:15:32
    //   @PJL PRINTLOG ITEM = 3,<user>
    //   @PJL PRINTLOG ITEM = 4,<host>
    //   @PJL SET JOBTIME = 20260506091532
    std::optional<std::string> printlog_timestamp;  // formato livre humano
    std::optional<std::string> jobtime;              // YYYYMMDDhhmmss
};

#endif  // JOB_CONFIG_HPP
