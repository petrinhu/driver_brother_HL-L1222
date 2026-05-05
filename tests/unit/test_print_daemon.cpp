#include "daemon/PrintDaemon.hpp"
#include "domain/interface/ILogger.hpp"
#include "domain/interface/IPrinterEncoder.hpp"
#include "domain/interface/ITelemetry.hpp"
#include "infra/cups/CupsGateway.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

class FakeEncoder : public IPrinterEncoder {
public:
    bool throw_on_chunk = false;

    std::vector<uint8_t> encode(const PrintJob& /*job*/) override {
        return {};
    }
    std::vector<uint8_t> begin_stream() override { return {}; }
    std::vector<uint8_t> end_stream() override { return {}; }
    std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) override {
        if (throw_on_chunk) {
            throw std::runtime_error("encoder fail");
        }
        chunks_seen.push_back(chunk);
        return {};
    }

    std::vector<std::vector<uint8_t>> chunks_seen;
};

class FakeTelemetry : public ITelemetry {
public:
    void start() override { started = true; }
    void broadcast(const std::string& message) const override {
        messages.push_back(message);
    }

    bool started = false;
    mutable std::vector<std::string> messages;
};

class FakeLogger : public ILogger {
public:
    void log(LogLevel level, std::string_view message) override {
        records.emplace_back(level, std::string(message));
    }
    std::vector<std::pair<LogLevel, std::string>> records;
};

class FakeGateway : public CupsGateway {
public:
    void enqueue(std::vector<uint8_t> chunk) {
        chunks_.push(std::move(chunk));
    }
    std::vector<uint8_t> read_next_chunk(size_t /*chunk_size*/) override {
        if (chunks_.empty()) {
            return {};
        }
        auto next = std::move(chunks_.front());
        chunks_.pop();
        return next;
    }
private:
    std::queue<std::vector<uint8_t>> chunks_;
};

TEST(PrintDaemonTest, BroadcastsStartedAndFinishedWhenGatewayDrains) {
    auto encoder = std::make_unique<FakeEncoder>();
    auto telemetry = std::make_unique<FakeTelemetry>();
    auto gateway = std::make_unique<FakeGateway>();

    auto* telemetry_raw = telemetry.get();

    auto logger = std::make_unique<FakeLogger>();
    PrintDaemon daemon(std::move(encoder), std::move(telemetry), std::move(logger),
                       std::move(gateway));
    daemon.run();

    EXPECT_TRUE(telemetry_raw->started);
    ASSERT_EQ(telemetry_raw->messages.size(), 2u);
    EXPECT_EQ(telemetry_raw->messages[0], "Daemon started");
    EXPECT_EQ(telemetry_raw->messages[1], "Job finished");
}

TEST(PrintDaemonTest, ProcessesChunksUntilGatewayEmpty) {
    auto encoder = std::make_unique<FakeEncoder>();
    auto telemetry = std::make_unique<FakeTelemetry>();
    auto gateway = std::make_unique<FakeGateway>();

    gateway->enqueue({0x01, 0x02});
    gateway->enqueue({0x03});

    auto* encoder_raw = encoder.get();

    auto logger = std::make_unique<FakeLogger>();
    PrintDaemon daemon(std::move(encoder), std::move(telemetry), std::move(logger),
                       std::move(gateway));
    daemon.run();

    ASSERT_EQ(encoder_raw->chunks_seen.size(), 2u);
    EXPECT_EQ(encoder_raw->chunks_seen[0], (std::vector<uint8_t>{0x01, 0x02}));
    EXPECT_EQ(encoder_raw->chunks_seen[1], (std::vector<uint8_t>{0x03}));
}

TEST(PrintDaemonTest, LogsInfoOnSuccessAndErrorOnException) {
    auto encoder_ok = std::make_unique<FakeEncoder>();
    auto telemetry_ok = std::make_unique<FakeTelemetry>();
    auto gateway_ok = std::make_unique<FakeGateway>();
    auto logger_ok = std::make_unique<FakeLogger>();
    auto* logger_ok_raw = logger_ok.get();
    PrintDaemon daemon_ok(std::move(encoder_ok), std::move(telemetry_ok),
                          std::move(logger_ok), std::move(gateway_ok));
    daemon_ok.run();
    ASSERT_EQ(logger_ok_raw->records.size(), 1U);
    EXPECT_EQ(logger_ok_raw->records[0].first, LogLevel::Info);

    auto encoder_bad = std::make_unique<FakeEncoder>();
    encoder_bad->throw_on_chunk = true;
    auto telemetry_bad = std::make_unique<FakeTelemetry>();
    auto gateway_bad = std::make_unique<FakeGateway>();
    gateway_bad->enqueue({0xFF});
    auto logger_bad = std::make_unique<FakeLogger>();
    auto* logger_bad_raw = logger_bad.get();
    PrintDaemon daemon_bad(std::move(encoder_bad), std::move(telemetry_bad),
                           std::move(logger_bad), std::move(gateway_bad));
    daemon_bad.run();
    ASSERT_EQ(logger_bad_raw->records.size(), 1U);
    EXPECT_EQ(logger_bad_raw->records[0].first, LogLevel::Error);
    EXPECT_NE(logger_bad_raw->records[0].second.find("encoder fail"), std::string::npos);
}

TEST(PrintDaemonTest, BroadcastsFailedOnEncoderException) {
    auto encoder = std::make_unique<FakeEncoder>();
    encoder->throw_on_chunk = true;

    auto telemetry = std::make_unique<FakeTelemetry>();
    auto gateway = std::make_unique<FakeGateway>();
    gateway->enqueue({0xFF});

    auto* telemetry_raw = telemetry.get();

    auto logger = std::make_unique<FakeLogger>();
    PrintDaemon daemon(std::move(encoder), std::move(telemetry), std::move(logger),
                       std::move(gateway));
    daemon.run();

    EXPECT_TRUE(telemetry_raw->started);
    ASSERT_FALSE(telemetry_raw->messages.empty());
    EXPECT_EQ(telemetry_raw->messages.front(), "Daemon started");
    EXPECT_EQ(telemetry_raw->messages.back(), "Job failed");
}

}
