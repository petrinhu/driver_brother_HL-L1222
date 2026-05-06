#ifndef PRINTER_STATUS_HPP
#define PRINTER_STATUS_HPP

#include <cstdint>
#include <optional>
#include <string>

// Status atual da impressora HL-L1222 — derivado de @PJL INFO STATUS +
// @PJL INFO PAGECOUNT.
struct StatusInfo {
    std::uint32_t code = 0;          // CODE PJL (10001=READY, 40000=SLEEP,
                                      // 10003=WARMING_UP, 10006=PRINTING, ...)
    std::string display;              // DISPLAY 16-char, padded com espaço
    bool online = false;              // ONLINE=TRUE/FALSE
    std::optional<std::uint32_t> page_count;  // INFO PAGECOUNT (PAGECOUNT)
};

// Níveis de consumíveis — derivado de @PJL DINQUIRE BRINFOTONERREMAIN /
// BRINFODRUMREMAIN / BRINFOCOVERAGE.
struct SupplyLevels {
    std::optional<std::uint8_t> toner_remaining_pct;  // 0..100
    std::optional<std::uint8_t> drum_remaining_pct;   // 0..100
    std::optional<std::uint32_t> coverage_pct;         // average toner coverage
};

// Alertas de manutenção — derivado de @PJL DINQUIRE BRINFOJAMCOUNT /
// BRINFONEXTCARE.
struct MaintenanceAlerts {
    std::optional<std::uint32_t> jam_count;
    std::optional<std::uint32_t> next_care_pages;  // pages até próxima
                                                    // manutenção recomendada
};

// Identificação do firmware — derivado de @PJL INFO BRFIRMWARE / INFO ID.
struct PrinterIdentity {
    std::optional<std::string> model;       // "HL-L1222"
    std::optional<std::string> serial;      // "U67645H4L127295"
    std::optional<std::string> firmware_id; // "MAIN"
    std::optional<std::string> firmware_ver;// "1.00"
    std::optional<std::string> model_code;  // "84UN11" (de INFO ID)
};

#endif  // PRINTER_STATUS_HPP
