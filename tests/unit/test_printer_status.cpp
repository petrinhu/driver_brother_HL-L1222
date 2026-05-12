// BrotherPrinterStatus testes.
// Validamos somente o caminho de OPEN-FAIL (sem hardware) — a lógica de
// parsing está no PjlResponseParser, já com 10 testes; o Status apenas
// orquestra queries e mapeia campos. Hardware-dependent integration ficou
// em VAL-FINAL.

#include "infra/usb/BackchannelReader.hpp"
#include "infra/usb/BrotherPrinterStatus.hpp"

#include <gtest/gtest.h>

TEST(BrotherPrinterStatusTest, OpenFailGracefulOnNonExistentDevice) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    ASSERT_FALSE(reader.is_open());

    BrotherPrinterStatus status(reader);
    auto info = status.printer_status();
    EXPECT_EQ(info.code, 0U);
    EXPECT_FALSE(info.online);
    EXPECT_FALSE(info.page_count.has_value());

    auto supplies = status.supply_levels();
    EXPECT_FALSE(supplies.toner_remaining_pct.has_value());
    EXPECT_FALSE(supplies.drum_remaining_pct.has_value());

    auto alerts = status.maintenance_alerts();
    EXPECT_FALSE(alerts.jam_count.has_value());

    auto id = status.printer_identity();
    EXPECT_FALSE(id.model.has_value());
}

TEST(BrotherPrinterStatusTest, EnableUnsolicitedReturnsFalseWithoutHardware) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    BrotherPrinterStatus status(reader);
    EXPECT_FALSE(status.enable_unsolicited_status());
}

TEST(BrotherPrinterStatusTest, FunctionCapabilityGracefulOnNonExistentDevice) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    BrotherPrinterStatus status(reader);
    auto cap = status.function_capability();
    EXPECT_FALSE(cap.printer.has_value());
    EXPECT_FALSE(cap.duplex.has_value());
    EXPECT_FALSE(cap.color.has_value());
    EXPECT_FALSE(cap.max_resolution_dpi.has_value());
}

TEST(BrotherPrinterStatusTest, MaintenanceInfoGracefulOnNonExistentDevice) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    BrotherPrinterStatus status(reader);
    auto info = status.maintenance_info();
    EXPECT_FALSE(info.total_pages_printed.has_value());
    EXPECT_FALSE(info.jam_count.has_value());
    EXPECT_FALSE(info.last_jam_place.has_value());
}

TEST(BrotherPrinterStatusTest, ModelInfoGracefulOnNonExistentDevice) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    BrotherPrinterStatus status(reader);
    auto info = status.model_info();
    EXPECT_FALSE(info.model.has_value());
    EXPECT_FALSE(info.region.has_value());
    EXPECT_FALSE(info.functional_id.has_value());
}

TEST(BrotherPrinterStatusTest, DeviceDateTimeGracefulOnNonExistentDevice) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    BrotherPrinterStatus status(reader);
    auto dt = status.device_datetime();
    EXPECT_FALSE(dt.raw.has_value());
    EXPECT_FALSE(dt.year.has_value());
}

TEST(BrotherPrinterStatusTest, EnableMaintenanceNotificationsFalseWithoutHardware) {
    BackchannelReader reader("/nonexistent/lp_test_device");
    BrotherPrinterStatus status(reader);
    EXPECT_FALSE(status.enable_maintenance_notifications());
}
