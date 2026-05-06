#include "domain/interface/ILogger.hpp"
#include "infra/logging/StructuredLogger.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

class TempDir {
public:
    TempDir() {
        static std::atomic<std::uint64_t> counter{0};
        path_ = fs::temp_directory_path() /
                ("brhll1222_logger_test_" + std::to_string(::getpid()) + "_" +
                 std::to_string(counter.fetch_add(1)));
        fs::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path_, ec);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;
    TempDir(TempDir&&) = delete;
    TempDir& operator=(TempDir&&) = delete;

    [[nodiscard]] fs::path info_log() const { return path_ / "saude.json"; }
    [[nodiscard]] fs::path error_log() const { return path_ / "errors.json"; }
    [[nodiscard]] const fs::path& dir() const { return path_; }

private:
    fs::path path_;
};

std::string read_all(const fs::path& p) {
    std::ifstream in(p);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

}  // namespace

TEST(StructuredLoggerTest, InfoWritesToInfoPathOnly) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());

    logger.info("daemon up");

    ASSERT_TRUE(fs::exists(tmp.info_log()));
    EXPECT_FALSE(fs::exists(tmp.error_log()));

    auto content = read_all(tmp.info_log());
    EXPECT_NE(content.find("\"level\":\"INFO\""), std::string::npos);
    EXPECT_NE(content.find("\"message\":\"daemon up\""), std::string::npos);
}

TEST(StructuredLoggerTest, WarnAndErrorWriteToErrorPath) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());

    logger.warn("flaky cups");
    logger.error("boom");

    ASSERT_TRUE(fs::exists(tmp.error_log()));
    auto content = read_all(tmp.error_log());
    EXPECT_NE(content.find("\"level\":\"WARN\""), std::string::npos);
    EXPECT_NE(content.find("\"level\":\"ERROR\""), std::string::npos);
    EXPECT_NE(content.find("\"message\":\"flaky cups\""), std::string::npos);
    EXPECT_NE(content.find("\"message\":\"boom\""), std::string::npos);
}

TEST(StructuredLoggerTest, TimestampIsIso8601Utc) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());

    logger.info("x");

    auto content = read_all(tmp.info_log());
    std::regex iso(R"("timestamp":"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?Z")");
    EXPECT_TRUE(std::regex_search(content, iso))
        << "no ISO 8601 UTC timestamp in: " << content;
}

TEST(StructuredLoggerTest, JsonEscapesQuotesBackslashAndControlChars) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());

    logger.info("path C:\\tmp \"quoted\"\nnext");

    auto content = read_all(tmp.info_log());
    EXPECT_NE(content.find(R"("message":"path C:\\tmp \"quoted\"\nnext")"), std::string::npos)
        << "raw: " << content;
}

TEST(StructuredLoggerTest, RotatesWhenSizeExceedsThreshold) {
    TempDir tmp;
    constexpr std::size_t MAX_BYTES = 256;
    constexpr std::size_t KEEP = 2;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string(),
                            MAX_BYTES, KEEP);

    std::string big(200, 'A');
    for (int i = 0; i < 5; ++i) {
        logger.info(big);
    }

    EXPECT_TRUE(fs::exists(tmp.info_log()));
    EXPECT_TRUE(fs::exists(tmp.dir() / "saude.json.1"));
}

TEST(StructuredLoggerTest, RotationDropsOldestBeyondKeep) {
    TempDir tmp;
    constexpr std::size_t MAX_BYTES = 100;
    constexpr std::size_t KEEP = 1;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string(),
                            MAX_BYTES, KEEP);

    std::string big(150, 'B');
    for (int i = 0; i < 6; ++i) {
        logger.info(big);
    }

    EXPECT_TRUE(fs::exists(tmp.info_log()));
    EXPECT_TRUE(fs::exists(tmp.dir() / "saude.json.1"));
    EXPECT_FALSE(fs::exists(tmp.dir() / "saude.json.2"));
}

TEST(StructuredLoggerTest, RespectsMinLevelFilter) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());
    logger.set_min_level(LogLevel::Warn);

    logger.debug("hidden-debug");
    logger.info("hidden-info");
    logger.warn("visible-warn");

    EXPECT_FALSE(fs::exists(tmp.info_log()));
    ASSERT_TRUE(fs::exists(tmp.error_log()));
    auto content = read_all(tmp.error_log());
    EXPECT_EQ(content.find("hidden-debug"), std::string::npos);
    EXPECT_EQ(content.find("hidden-info"), std::string::npos);
    EXPECT_NE(content.find("visible-warn"), std::string::npos);
}

TEST(StructuredLoggerTest, LogsPrinterStatusWithCategory) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());

    StatusInfo info;
    info.code = 10001;
    info.display = "READY";
    info.online = true;
    info.page_count = 7900;
    SupplyLevels sup;
    sup.toner_remaining_pct = 87U;
    sup.drum_remaining_pct = 95U;
    MaintenanceAlerts alerts;
    alerts.jam_count = 3U;

    logger.log_printer_status(info, sup, alerts);

    ASSERT_TRUE(fs::exists(tmp.info_log()));
    auto content = read_all(tmp.info_log());
    EXPECT_NE(content.find("\"category\":\"printer_status\""), std::string::npos);
    EXPECT_NE(content.find("\"code\":10001"), std::string::npos);
    EXPECT_NE(content.find("\"display\":\"READY\""), std::string::npos);
    EXPECT_NE(content.find("\"online\":true"), std::string::npos);
    EXPECT_NE(content.find("\"page_count\":7900"), std::string::npos);
    EXPECT_NE(content.find("\"toner_pct\":87"), std::string::npos);
    EXPECT_NE(content.find("\"drum_pct\":95"), std::string::npos);
    EXPECT_NE(content.find("\"jam_count\":3"), std::string::npos);
}

TEST(StructuredLoggerTest, LogsPrinterStatusOmitsAbsentFields) {
    TempDir tmp;
    StructuredLogger logger(tmp.info_log().string(), tmp.error_log().string());

    StatusInfo info;
    info.code = 40000;
    info.display = "SLEEP";
    info.online = true;
    SupplyLevels sup;
    MaintenanceAlerts alerts;

    logger.log_printer_status(info, sup, alerts);

    auto content = read_all(tmp.info_log());
    EXPECT_NE(content.find("\"code\":40000"), std::string::npos);
    EXPECT_EQ(content.find("\"toner_pct\""), std::string::npos);
    EXPECT_EQ(content.find("\"page_count\""), std::string::npos);
    EXPECT_EQ(content.find("\"jam_count\""), std::string::npos);
}
