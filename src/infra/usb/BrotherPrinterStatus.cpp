#include "BrotherPrinterStatus.hpp"
#include "../../domain/entities/PjlResponse.hpp"

#include <map>
#include <string>
#include <vector>

namespace {

// Helper: parse uint32 de string "12345" — retorna nullopt se falhar.
std::optional<std::uint32_t> parse_u32(const std::string& s) {
    if (s.empty()) return std::nullopt;
    try {
        return static_cast<std::uint32_t>(std::stoul(s));
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<std::uint8_t> parse_u8(const std::string& s) {
    if (auto v = parse_u32(s); v && *v <= 255) {
        return static_cast<std::uint8_t>(*v);
    }
    return std::nullopt;
}

}  // namespace

BrotherPrinterStatus::BrotherPrinterStatus(BackchannelReader& reader,
                                           std::chrono::milliseconds query_timeout)
    : reader_(reader), query_timeout_(query_timeout) {}

bool BrotherPrinterStatus::enable_unsolicited_status() {
    // Format Brother: "@PJL DEFAULT NOTIFYBRDEVSTATUS=ON" + "@PJL USTATUS DEVICE=ON".
    // BackchannelReader::send_query envelopa em UEL+@PJL+cmd+UEL.
    bool ok = reader_.send_query("DEFAULT NOTIFYBRDEVSTATUS=ON");
    ok = reader_.send_query("USTATUS DEVICE=ON") && ok;
    return ok;
}

StatusInfo BrotherPrinterStatus::printer_status() {
    StatusInfo info;
    PjlResponse last_status;
    PjlResponse last_pgcount;

    reader_.drain();

    reader_.on_response([&](const PjlResponse& r) {
        if (r.command == "INFO STATUS" || r.command == "USTATUS DEVICE") {
            last_status = r;
        } else if (r.command == "INFO PAGECOUNT") {
            last_pgcount = r;
        }
    });

    (void)reader_.send_query("INFO STATUS");
    (void)reader_.send_query("INFO PAGECOUNT");
    (void)reader_.poll(query_timeout_);

    if (auto it = last_status.fields.find("CODE"); it != last_status.fields.end()) {
        if (auto v = parse_u32(it->second); v) info.code = *v;
    }
    if (auto it = last_status.fields.find("DISPLAY"); it != last_status.fields.end()) {
        info.display = it->second;
    }
    if (auto it = last_status.fields.find("ONLINE"); it != last_status.fields.end()) {
        info.online = (it->second == "TRUE" || it->second == "true"
                       || it->second == "1");
    }
    if (auto it = last_pgcount.fields.find("PAGECOUNT");
        it != last_pgcount.fields.end()) {
        info.page_count = parse_u32(it->second);
    }
    return info;
}

SupplyLevels BrotherPrinterStatus::supply_levels() {
    SupplyLevels lvl;
    std::map<std::string, std::string> kv;

    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        for (const auto& [k, v] : r.fields) {
            kv[k] = v;
        }
    });

    (void)reader_.send_query("DINQUIRE BRINFOTONERREMAIN");
    (void)reader_.send_query("DINQUIRE BRINFODRUMREMAIN");
    (void)reader_.send_query("DINQUIRE BRINFOCOVERAGE");
    (void)reader_.poll(query_timeout_);

    if (auto it = kv.find("BRINFOTONERREMAIN"); it != kv.end()) {
        lvl.toner_remaining_pct = parse_u8(it->second);
    }
    if (auto it = kv.find("BRINFODRUMREMAIN"); it != kv.end()) {
        lvl.drum_remaining_pct = parse_u8(it->second);
    }
    if (auto it = kv.find("BRINFOCOVERAGE"); it != kv.end()) {
        lvl.coverage_pct = parse_u32(it->second);
    }
    return lvl;
}

MaintenanceAlerts BrotherPrinterStatus::maintenance_alerts() {
    MaintenanceAlerts alerts;
    std::map<std::string, std::string> kv;

    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        for (const auto& [k, v] : r.fields) {
            kv[k] = v;
        }
    });

    (void)reader_.send_query("DINQUIRE BRINFOJAMCOUNT");
    (void)reader_.send_query("DINQUIRE BRINFONEXTCARE");
    (void)reader_.poll(query_timeout_);

    if (auto it = kv.find("BRINFOJAMCOUNT"); it != kv.end()) {
        alerts.jam_count = parse_u32(it->second);
    }
    if (auto it = kv.find("BRINFONEXTCARE"); it != kv.end()) {
        alerts.next_care_pages = parse_u32(it->second);
    }
    return alerts;
}

PrinterIdentity BrotherPrinterStatus::printer_identity() {
    PrinterIdentity id;
    PjlResponse fw;
    PjlResponse infoid;

    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        if (r.command == "INFO BRFIRMWARE") fw = r;
        else if (r.command == "INFO ID") infoid = r;
    });

    (void)reader_.send_query("INFO ID");
    (void)reader_.send_query("INFO BRFIRMWARE");
    (void)reader_.poll(query_timeout_);

    if (auto it = fw.fields.find("MODEL"); it != fw.fields.end()) {
        id.model = it->second;
    }
    if (auto it = fw.fields.find("SERIAL"); it != fw.fields.end()) {
        id.serial = it->second;
    }
    if (auto it = fw.fields.find("FIRMID"); it != fw.fields.end()) {
        id.firmware_id = it->second;
    }
    if (auto it = fw.fields.find("FIRMVER"); it != fw.fields.end()) {
        id.firmware_ver = it->second;
    }
    // INFO ID retorna string entre aspas como "Brother HL-L1222:84UN11:Ver1.00".
    // Extrai model_code (segundo campo separado por ':').
    if (!infoid.args.empty()) {
        const auto& s = infoid.args;
        const auto first = s.find(':');
        if (first != std::string::npos) {
            const auto second = s.find(':', first + 1);
            if (second != std::string::npos) {
                id.model_code = s.substr(first + 1, second - first - 1);
            }
        }
    }
    return id;
}
