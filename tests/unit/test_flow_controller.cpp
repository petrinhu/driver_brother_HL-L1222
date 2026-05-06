#include "infra/usb/UsbFlowController.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <thread>

TEST(UsbFlowControllerTest, PauseCodeClassification) {
    EXPECT_FALSE(UsbFlowController::is_pause_code(10001));   // READY
    EXPECT_FALSE(UsbFlowController::is_pause_code(10003));   // WARMING UP
    EXPECT_FALSE(UsbFlowController::is_pause_code(10006));   // PRINTING
    EXPECT_FALSE(UsbFlowController::is_pause_code(40000));   // SLEEP
    EXPECT_TRUE(UsbFlowController::is_pause_code(30001));    // warning band
    EXPECT_TRUE(UsbFlowController::is_pause_code(35000));    // warning band
    EXPECT_FALSE(UsbFlowController::is_pause_code(50001));   // abort band
}

TEST(UsbFlowControllerTest, AbortCodeClassification) {
    EXPECT_FALSE(UsbFlowController::is_abort_code(10001));
    EXPECT_FALSE(UsbFlowController::is_abort_code(40000));
    EXPECT_TRUE(UsbFlowController::is_abort_code(50001));
    EXPECT_TRUE(UsbFlowController::is_abort_code(99999));
}

TEST(UsbFlowControllerTest, AbortsOnFatalCode) {
    StatusInfo s;
    s.code = 50100;
    s.display = "COVER OPEN";
    s.online = true;
    UsbFlowController fc([&]{ return s; });
    // Tick com bytes acima do threshold para forçar status check.
    EXPECT_FALSE(fc.tick(70000));
    EXPECT_TRUE(fc.should_abort());
    EXPECT_NE(fc.last_reason().find("abort"), std::string::npos);
}

TEST(UsbFlowControllerTest, PausesOnWarningCode) {
    StatusInfo s;
    s.code = 31000;
    s.display = "PAPER LOW";
    s.online = true;
    UsbFlowController fc([&]{ return s; });
    EXPECT_FALSE(fc.tick(70000));
    EXPECT_FALSE(fc.should_abort());
    EXPECT_NE(fc.last_reason().find("pause"), std::string::npos);
}

TEST(UsbFlowControllerTest, AbortsOnOffline) {
    StatusInfo s;
    s.code = 10001;
    s.online = false;
    UsbFlowController fc([&]{ return s; });
    EXPECT_FALSE(fc.tick(70000));
    EXPECT_TRUE(fc.should_abort());
    EXPECT_NE(fc.last_reason().find("offline"), std::string::npos);
}

TEST(UsbFlowControllerTest, PassesWhenReady) {
    StatusInfo s;
    s.code = 10001;
    s.online = true;
    UsbFlowController fc([&]{ return s; });
    EXPECT_TRUE(fc.tick(70000));
    EXPECT_FALSE(fc.should_abort());
    EXPECT_TRUE(fc.last_reason().empty());
}

TEST(UsbFlowControllerTest, SkipsCheckWhenBytesInsufficient) {
    int call_count = 0;
    StatusInfo s; s.code = 10001; s.online = true;
    UsbFlowController fc([&]{ ++call_count; return s; });
    // Threshold default = 64 KB; primeiro tick com 100 bytes não dispara.
    EXPECT_TRUE(fc.tick(100));
    EXPECT_EQ(call_count, 0);
    // Acima do threshold dispara.
    EXPECT_TRUE(fc.tick(100000));
    EXPECT_EQ(call_count, 1);
}

TEST(UsbFlowControllerTest, WatchdogAbortsOnNoProgress) {
    StatusInfo s; s.code = 10001; s.online = true;
    UsbFlowController::Config cfg;
    cfg.watchdog_timeout = std::chrono::seconds(0);  // expira imediatamente
    UsbFlowController fc([&]{ return s; }, cfg);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_FALSE(fc.tick(0));
    EXPECT_TRUE(fc.should_abort());
    EXPECT_NE(fc.last_reason().find("watchdog"), std::string::npos);
}
