#include "domain/interface/ITelemetry.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {

// Mock que captura broadcasts em vector.
class MockTelemetry : public ITelemetry {
public:
    void start() override {}
    void broadcast(const std::string& msg) const override {
        messages.push_back(msg);
    }
    mutable std::vector<std::string> messages;
};

}  // namespace

TEST(TelemetryEventTest, UsbPressureSerializesAllFields) {
    MockTelemetry t;
    UsbPressureEvent e;
    e.bytes_in_flight = 4096;
    e.bytes_sent_total = 1048576;
    e.printer_code = 10001;
    e.printer_display = "READY";
    e.printer_online = true;
    e.backpressure_retries = 2;
    e.watchdog_seconds_left = 28;

    t.broadcast_event(e);

    ASSERT_EQ(t.messages.size(), 1U);
    const auto& json = t.messages[0];
    EXPECT_NE(json.find("\"event\":\"usb_pressure\""), std::string::npos);
    EXPECT_NE(json.find("\"bytes_in_flight\":4096"), std::string::npos);
    EXPECT_NE(json.find("\"bytes_sent_total\":1048576"), std::string::npos);
    EXPECT_NE(json.find("\"printer_code\":10001"), std::string::npos);
    EXPECT_NE(json.find("\"printer_display\":\"READY\""), std::string::npos);
    EXPECT_NE(json.find("\"printer_online\":true"), std::string::npos);
    EXPECT_NE(json.find("\"backpressure_retries\":2"), std::string::npos);
    EXPECT_NE(json.find("\"watchdog_seconds_left\":28"), std::string::npos);
}

TEST(TelemetryEventTest, UsbPressureOfflineFlagSerializes) {
    MockTelemetry t;
    UsbPressureEvent e;
    e.printer_online = false;
    t.broadcast_event(e);
    EXPECT_NE(t.messages[0].find("\"printer_online\":false"), std::string::npos);
}

TEST(TelemetryEventTest, JobLifecycleStarted) {
    MockTelemetry t;
    JobLifecycleEvent e;
    e.stage = JobLifecycleStage::Started;
    e.job_name = "TestJob";
    t.broadcast_event(e);
    EXPECT_NE(t.messages[0].find("\"stage\":\"started\""), std::string::npos);
    EXPECT_NE(t.messages[0].find("\"job_name\":\"TestJob\""), std::string::npos);
}

TEST(TelemetryEventTest, JobLifecyclePageProcessed) {
    MockTelemetry t;
    JobLifecycleEvent e;
    e.stage = JobLifecycleStage::PageProcessed;
    e.job_name = "Doc";
    e.page_index = 3;
    t.broadcast_event(e);
    EXPECT_NE(t.messages[0].find("\"stage\":\"page_processed\""), std::string::npos);
    EXPECT_NE(t.messages[0].find("\"page_index\":3"), std::string::npos);
}

TEST(TelemetryEventTest, JobLifecycleCheckpoint) {
    MockTelemetry t;
    JobLifecycleEvent e;
    e.stage = JobLifecycleStage::CheckpointRestart;
    e.job_name = "Big";
    e.page_index = 11;
    e.reason = "BR_PAGES_PER_JOB=10";
    t.broadcast_event(e);
    EXPECT_NE(t.messages[0].find("\"stage\":\"checkpoint_restart\""), std::string::npos);
    EXPECT_NE(t.messages[0].find("\"reason\":\"BR_PAGES_PER_JOB=10\""), std::string::npos);
}

TEST(TelemetryEventTest, JobLifecycleAborted) {
    MockTelemetry t;
    JobLifecycleEvent e;
    e.stage = JobLifecycleStage::Aborted;
    e.job_name = "X";
    e.reason = "watchdog timeout";
    t.broadcast_event(e);
    EXPECT_NE(t.messages[0].find("\"stage\":\"aborted\""), std::string::npos);
    EXPECT_NE(t.messages[0].find("\"reason\":\"watchdog timeout\""), std::string::npos);
}

TEST(TelemetryEventTest, JobLifecycleOptionalFieldsOmitted) {
    MockTelemetry t;
    JobLifecycleEvent e;
    e.stage = JobLifecycleStage::Finished;
    e.job_name = "Done";
    t.broadcast_event(e);
    EXPECT_EQ(t.messages[0].find("\"page_index\""), std::string::npos);
    EXPECT_EQ(t.messages[0].find("\"reason\""), std::string::npos);
}

TEST(TelemetryEventTest, JsonEscapesQuotesInDisplay) {
    MockTelemetry t;
    UsbPressureEvent e;
    e.printer_display = "JAM \"FRONT\"";
    t.broadcast_event(e);
    EXPECT_NE(t.messages[0].find("JAM \\\"FRONT\\\""), std::string::npos);
}
