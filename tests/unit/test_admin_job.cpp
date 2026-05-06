#include "infra/encoders/BrotherAdminJob.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace {

bool contains(const std::vector<std::uint8_t>& haystack,
              const std::string& needle) {
    return std::search(haystack.begin(), haystack.end(),
                       needle.begin(), needle.end()) != haystack.end();
}

}  // namespace

TEST(BrotherAdminJobTest, EmitsUelAndPjlFraming) {
    JobConfig cfg;
    cfg.auto_sleep = 5;
    BrotherAdminJob job(cfg);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "\x1B%-12345X"));
    EXPECT_TRUE(contains(bytes, "@PJL JOB NAME=\"DRV_JOB\""));
    EXPECT_TRUE(contains(bytes, "@PJL EOJ NAME=\"DRV_JOB\""));
}

TEST(BrotherAdminJobTest, NoEnterLanguagePcl) {
    JobConfig cfg; cfg.auto_sleep = 5;
    BrotherAdminJob job(cfg);
    auto bytes = job.serialize();
    // Admin job não emite raster nem PCL.
    EXPECT_FALSE(contains(bytes, "@PJL ENTER LANGUAGE"));
    EXPECT_FALSE(contains(bytes, "\x1B*b1030m"));
}

TEST(BrotherAdminJobTest, PersistTrueUsesDefault) {
    JobConfig cfg;
    cfg.auto_sleep = 30;
    BrotherAdminJob job(cfg, /*persist=*/true);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "@PJL DEFAULT AUTOSLEEP = 30"));
    EXPECT_FALSE(contains(bytes, "@PJL SET AUTOSLEEP"));
}

TEST(BrotherAdminJobTest, PersistFalseUsesSet) {
    JobConfig cfg;
    cfg.auto_sleep = 30;
    BrotherAdminJob job(cfg, /*persist=*/false);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "@PJL SET AUTOSLEEP = 30"));
    EXPECT_FALSE(contains(bytes, "@PJL DEFAULT AUTOSLEEP"));
}

TEST(BrotherAdminJobTest, EmitsTimeoutSleepWhenSet) {
    JobConfig cfg;
    cfg.timeout_sleep = 99;
    BrotherAdminJob job(cfg);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "@PJL DEFAULT TIMEOUTSLEEP = 99"));
}

TEST(BrotherAdminJobTest, OmitsUnsetFields) {
    JobConfig cfg;
    cfg.auto_sleep = 5;  // só este field
    BrotherAdminJob job(cfg);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "AUTOSLEEP"));
    EXPECT_FALSE(contains(bytes, "TIMEOUTSLEEP"));
    EXPECT_FALSE(contains(bytes, "ECONOMODE"));
    EXPECT_FALSE(contains(bytes, "PAPER"));
}

TEST(BrotherAdminJobTest, EmitsEconomodeAndHqmmode) {
    JobConfig cfg;
    cfg.economode = true;
    cfg.hqm_mode = false;
    BrotherAdminJob job(cfg);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "@PJL DEFAULT ECONOMODE = ON"));
    EXPECT_TRUE(contains(bytes, "@PJL DEFAULT HQMMODE = OFF"));
}

TEST(BrotherAdminJobTest, JobNameOverride) {
    JobConfig cfg;
    cfg.job_name = "ADMIN_SLEEP";
    cfg.auto_sleep = 1;
    BrotherAdminJob job(cfg);
    auto bytes = job.serialize();
    EXPECT_TRUE(contains(bytes, "@PJL JOB NAME=\"ADMIN_SLEEP\""));
    EXPECT_TRUE(contains(bytes, "@PJL EOJ NAME=\"ADMIN_SLEEP\""));
}
