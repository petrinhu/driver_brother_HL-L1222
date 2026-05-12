#ifndef I_PRINTER_STATUS_HPP
#define I_PRINTER_STATUS_HPP

#include "../entities/PrinterStatus.hpp"

// Interface de leitura tipada de status da impressora. Implementação
// canônica usa BackchannelReader + PjlResponseParser para consultar
// queries PJL e mapear os fields nas structs.
class IPrinterStatus {
public:
    IPrinterStatus() = default;
    virtual ~IPrinterStatus() = default;
    IPrinterStatus(const IPrinterStatus&) = delete;
    IPrinterStatus& operator=(const IPrinterStatus&) = delete;
    IPrinterStatus(IPrinterStatus&&) = delete;
    IPrinterStatus& operator=(IPrinterStatus&&) = delete;

    [[nodiscard]] virtual StatusInfo printer_status() = 0;
    [[nodiscard]] virtual SupplyLevels supply_levels() = 0;
    [[nodiscard]] virtual MaintenanceAlerts maintenance_alerts() = 0;
    [[nodiscard]] virtual PrinterIdentity printer_identity() = 0;

    // Métodos extras descobertos via análise estática de BRAppDevKitQuery2.dll
    // (Brother iPrint&Scan). Default no-op para implementações antigas.
    [[nodiscard]] virtual FunctionCapability function_capability() {
        return {};
    }
    [[nodiscard]] virtual MaintenanceInfo maintenance_info() {
        return {};
    }
    [[nodiscard]] virtual ModelInfo model_info() {
        return {};
    }
    [[nodiscard]] virtual DeviceDateTime device_datetime() {
        return {};
    }
};

#endif  // I_PRINTER_STATUS_HPP
