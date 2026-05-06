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
