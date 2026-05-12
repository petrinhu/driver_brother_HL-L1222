#ifndef BROTHER_PRINTER_STATUS_HPP
#define BROTHER_PRINTER_STATUS_HPP

#include "../../domain/interface/IPrinterStatus.hpp"
#include "BackchannelReader.hpp"

#include <chrono>

// Implementação canônica de IPrinterStatus para a Brother HL-L1222.
// Encapsula um BackchannelReader, dispara queries PJL específicas e
// mapeia os fields da resposta em structs do domain.
//
// Ownership: este objeto NÃO é dono do reader. Caller passa referência.
// Isso permite que o daemon mantenha um único reader compartilhado entre
// status reads pontuais e o loop de USTATUS contínuo.
class BrotherPrinterStatus : public IPrinterStatus {
public:
    explicit BrotherPrinterStatus(
        BackchannelReader& reader,
        std::chrono::milliseconds query_timeout = std::chrono::milliseconds(2500));

    [[nodiscard]] StatusInfo printer_status() override;
    [[nodiscard]] SupplyLevels supply_levels() override;
    [[nodiscard]] MaintenanceAlerts maintenance_alerts() override;
    [[nodiscard]] PrinterIdentity printer_identity() override;

    // Queries extras descobertas via análise estática de BRAppDevKitQuery2.dll
    // (Brother iPrint&Scan / docs/research/win_driver_analysis.md).
    [[nodiscard]] FunctionCapability function_capability() override;
    [[nodiscard]] MaintenanceInfo maintenance_info() override;
    [[nodiscard]] ModelInfo model_info() override;
    [[nodiscard]] DeviceDateTime device_datetime() override;

    // Habilita push de eventos USTATUS DEVICE pelo firmware (READY/PRINTING/
    // sleep/etc.). Chamada uma vez no startup; eventos chegam via
    // BackchannelReader callback.
    [[nodiscard]] bool enable_unsolicited_status();

    // Habilita push de eventos USTATUS DEVICE + NOTIFYBRMAINTENANCE.
    // Spec aprendida de BRAppDevKitQuery2.dll — firmware Brother emite
    // notificações de manutenção (jam, low toner, etc.) quando habilitado.
    [[nodiscard]] bool enable_maintenance_notifications();

private:
    BackchannelReader& reader_;
    std::chrono::milliseconds query_timeout_;
};

#endif  // BROTHER_PRINTER_STATUS_HPP
