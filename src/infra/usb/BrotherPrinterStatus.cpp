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

bool BrotherPrinterStatus::enable_maintenance_notifications() {
    bool ok = reader_.send_query("DEFAULT NOTIFYBRMAINTENANCE=ON");
    ok = enable_unsolicited_status() && ok;
    return ok;
}

FunctionCapability BrotherPrinterStatus::function_capability() {
    FunctionCapability cap;
    std::map<std::string, std::string> kv;
    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        for (const auto& [k, v] : r.fields) {
            kv[k] = v;
        }
    });
    (void)reader_.send_query("INFO FUNCCAPABILITY");
    (void)reader_.poll(query_timeout_);

    auto parse_bool = [](const std::string& v) -> std::optional<bool> {
        if (v == "TRUE" || v == "true" || v == "1" || v == "YES") {
            return true;
        }
        if (v == "FALSE" || v == "false" || v == "0" || v == "NO") {
            return false;
        }
        return std::nullopt;
    };

    if (auto it = kv.find("PRINTER"); it != kv.end()) {
        cap.printer = parse_bool(it->second);
    }
    if (auto it = kv.find("SCANNER"); it != kv.end()) {
        cap.scanner = parse_bool(it->second);
    }
    if (auto it = kv.find("FAX"); it != kv.end()) {
        cap.fax = parse_bool(it->second);
    }
    if (auto it = kv.find("DUPLEX"); it != kv.end()) {
        cap.duplex = parse_bool(it->second);
    }
    if (auto it = kv.find("COLOR"); it != kv.end()) {
        cap.color = parse_bool(it->second);
    }
    if (auto it = kv.find("WIFI"); it != kv.end()) {
        cap.wifi = parse_bool(it->second);
    }
    if (auto it = kv.find("ETHERNET"); it != kv.end()) {
        cap.ethernet = parse_bool(it->second);
    }
    if (auto it = kv.find("MAXRESOLUTION"); it != kv.end()) {
        if (auto v = parse_u32(it->second); v) {
            cap.max_resolution_dpi = static_cast<std::uint16_t>(*v);
        }
    }
    if (auto it = kv.find("ENGINETYPE"); it != kv.end()) {
        cap.engine_type = it->second;
    } else if (auto it2 = kv.find("LASER"); it2 != kv.end()) {
        cap.engine_type = "LASER";
    }
    return cap;
}

MaintenanceInfo BrotherPrinterStatus::maintenance_info() {
    MaintenanceInfo info;
    std::map<std::string, std::string> kv;
    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        for (const auto& [k, v] : r.fields) {
            kv[k] = v;
        }
    });
    (void)reader_.send_query("INFO BRMAINTENANCE");
    (void)reader_.poll(query_timeout_);

    if (auto it = kv.find("TOTALPAGES"); it != kv.end()) {
        info.total_pages_printed = parse_u32(it->second);
    } else if (auto it2 = kv.find("PAGECOUNT"); it2 != kv.end()) {
        info.total_pages_printed = parse_u32(it2->second);
    }
    if (auto it = kv.find("JAMCOUNT"); it != kv.end()) {
        info.jam_count = parse_u32(it->second);
    } else if (auto it2 = kv.find("BRINFOJAMCOUNT"); it2 != kv.end()) {
        info.jam_count = parse_u32(it2->second);
    }
    if (auto it = kv.find("LASTJAMPAGE"); it != kv.end()) {
        info.last_jam_page = parse_u32(it->second);
    }
    if (auto it = kv.find("LASTJAMPLACE"); it != kv.end()) {
        info.last_jam_place = it->second;
    } else if (auto it2 = kv.find("BRJAMPLACE"); it2 != kv.end()) {
        info.last_jam_place = it2->second;
    }
    if (auto it = kv.find("NEXTDRUM"); it != kv.end()) {
        info.next_drum_replacement_pages = parse_u32(it->second);
    }
    if (auto it = kv.find("NEXTTONER"); it != kv.end()) {
        info.next_toner_replacement_pages = parse_u32(it->second);
    }
    if (auto it = kv.find("NEXTPICKUP"); it != kv.end()) {
        info.next_pickup_roller_replacement_pages = parse_u32(it->second);
    }
    return info;
}

ModelInfo BrotherPrinterStatus::model_info() {
    ModelInfo info;
    std::map<std::string, std::string> kv;
    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        for (const auto& [k, v] : r.fields) {
            kv[k] = v;
        }
    });
    (void)reader_.send_query("INFO BRMODELINFO");
    (void)reader_.poll(query_timeout_);

    if (auto it = kv.find("MODEL"); it != kv.end()) {
        info.model = it->second;
    }
    if (auto it = kv.find("MODELCODE"); it != kv.end()) {
        info.model_code = it->second;
    }
    if (auto it = kv.find("REGION"); it != kv.end()) {
        info.region = it->second;
    }
    if (auto it = kv.find("LANGUAGE"); it != kv.end()) {
        info.language = it->second;
    }
    if (auto it = kv.find("FUNCID"); it != kv.end()) {
        info.functional_id = it->second;
    }
    if (auto it = kv.find("SPECVER"); it != kv.end()) {
        info.spec_version = it->second;
    }
    return info;
}

DeviceDateTime BrotherPrinterStatus::device_datetime() {
    DeviceDateTime dt;
    std::map<std::string, std::string> kv;
    reader_.drain();
    reader_.on_response([&](const PjlResponse& r) {
        for (const auto& [k, v] : r.fields) {
            kv[k] = v;
        }
    });
    (void)reader_.send_query("DINQUIRE DATETIME");
    (void)reader_.poll(query_timeout_);

    if (auto it = kv.find("DATETIME"); it != kv.end()) {
        // Formato Brother: "YYYYMMDDhhmmss" (14 dígitos).
        dt.raw = it->second;
        if (it->second.size() == 14) {
            const auto& s = it->second;
            if (auto y = parse_u32(s.substr(0, 4)); y) {
                dt.year = static_cast<std::uint16_t>(*y);
            }
            if (auto m = parse_u8(s.substr(4, 2)); m) dt.month = m;
            if (auto d = parse_u8(s.substr(6, 2)); d) dt.day = d;
            if (auto h = parse_u8(s.substr(8, 2)); h) dt.hour = h;
            if (auto mi = parse_u8(s.substr(10, 2)); mi) dt.minute = mi;
            if (auto se = parse_u8(s.substr(12, 2)); se) dt.second = se;
        }
    }
    return dt;
}
