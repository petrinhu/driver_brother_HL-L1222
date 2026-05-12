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

// Capacidades de função — @PJL INFO FUNCCAPABILITY. Spec aprendida via
// análise estática de BRAppDevKitQuery2.dll (Brother iPrint&Scan).
// Vide docs/research/win_driver_analysis.md.
struct FunctionCapability {
    std::optional<bool> printer;
    std::optional<bool> scanner;
    std::optional<bool> fax;
    std::optional<bool> duplex;
    std::optional<bool> color;
    std::optional<bool> wifi;
    std::optional<bool> ethernet;
    std::optional<std::uint16_t> max_resolution_dpi;
    std::optional<std::string> engine_type;
};

// Manutenção detalhada — @PJL INFO BRMAINTENANCE.
struct MaintenanceInfo {
    std::optional<std::uint32_t> total_pages_printed;
    std::optional<std::uint32_t> jam_count;
    std::optional<std::uint32_t> last_jam_page;
    std::optional<std::string> last_jam_place;
    std::optional<std::uint32_t> next_drum_replacement_pages;
    std::optional<std::uint32_t> next_toner_replacement_pages;
    std::optional<std::uint32_t> next_pickup_roller_replacement_pages;
};

// Modelo detalhado — @PJL INFO BRMODELINFO.
struct ModelInfo {
    std::optional<std::string> model;
    std::optional<std::string> model_code;
    std::optional<std::string> region;
    std::optional<std::string> language;
    std::optional<std::string> functional_id;
    std::optional<std::string> spec_version;
};

// Data/hora interna — @PJL DINQUIRE DATETIME (YYYYMMDDhhmmss).
struct DeviceDateTime {
    std::optional<std::string> raw;
    std::optional<std::uint16_t> year;
    std::optional<std::uint8_t> month;
    std::optional<std::uint8_t> day;
    std::optional<std::uint8_t> hour;
    std::optional<std::uint8_t> minute;
    std::optional<std::uint8_t> second;
};

#endif  // PRINTER_STATUS_HPP
