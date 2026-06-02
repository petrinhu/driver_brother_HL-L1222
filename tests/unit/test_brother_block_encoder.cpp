#include "infra/encoders/BrotherBlockEncoder.hpp"
#include "infra/encoders/Mode9Codec.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <regex>
#include <string>
#include <vector>

namespace {

bool contains_seq(const std::vector<std::uint8_t>& haystack,
                  const std::string& needle) {
    return std::search(haystack.begin(), haystack.end(),
                       needle.begin(), needle.end()) != haystack.end();
}

bool starts_with(const std::vector<std::uint8_t>& h, const std::string& n) {
    if (h.size() < n.size()) return false;
    return std::equal(n.begin(), n.end(), h.begin());
}

bool ends_with(const std::vector<std::uint8_t>& h, const std::string& n) {
    if (h.size() < n.size()) return false;
    return std::equal(n.rbegin(), n.rend(), h.rbegin());
}

}  // namespace

TEST(BrotherBlockEncoderTest, BeginStreamHasFullPjlAndPclSetup) {
    BrotherBlockEncoder enc(8, "test.txt");
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(starts_with(bytes, "\x1B%-12345X"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL\n"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL JOB NAME=\"test.txt\""));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET RESOLUTION = 600"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL ENTER LANGUAGE = PCL"));
    EXPECT_TRUE(contains_seq(bytes, "\x1B" "E"));
    EXPECT_TRUE(contains_seq(bytes, "\x1B*b1030m"));
}

TEST(BrotherBlockEncoderTest, EndStreamHasFormFeedAndEoj) {
    BrotherBlockEncoder enc(8, "test.txt");
    (void)enc.begin_stream();
    auto bytes = enc.end_stream();
    EXPECT_TRUE(contains_seq(bytes, "1030M\x0C"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL EOJ"));
    EXPECT_TRUE(ends_with(bytes, "\x1B%-12345X"));
}

TEST(BrotherBlockEncoderTest, EmitsBlockOnFullBand) {
    constexpr std::size_t LINE_BYTES = 8;
    constexpr std::size_t LINES_PER_BAND = 128;
    BrotherBlockEncoder enc(LINE_BYTES);
    (void)enc.begin_stream();
    std::vector<std::uint8_t> data(LINE_BYTES * LINES_PER_BAND, 0);
    auto out = enc.process_chunk(data);
    // 128 blank lines = 128 bytes (cada uma 0xFF) + 2 byte block header
    // Block format: "<N>w\x00\x80" + body
    std::vector<std::uint8_t> needle = {'w', 0x00, 0x80};
    auto it = std::search(out.begin(), out.end(),
                          needle.begin(), needle.end());
    EXPECT_NE(it, out.end()) << "block prefix w\\x00\\x80 not found in "
                              << out.size() << " byte output";
}

TEST(BrotherBlockEncoderTest, BlankBandUsesShortRepresentation) {
    constexpr std::size_t LINE_BYTES = 100;
    BrotherBlockEncoder enc(LINE_BYTES);
    (void)enc.begin_stream();
    std::vector<std::uint8_t> data(LINE_BYTES * 128, 0);
    auto out = enc.process_chunk(data);
    // Total emitted bytes for 128 blank lines: ~128 + few overhead
    EXPECT_LT(out.size(), 200U);
    EXPECT_GT(out.size(), 100U);
}

TEST(BrotherBlockEncoderTest, MatchesGroundTruthFraming) {
    // Verifica que cabeçalho/footer batem com captura oficial
    BrotherBlockEncoder enc(620, "Arquivo.txt");
    auto begin = enc.begin_stream();
    auto end = enc.end_stream();
    // Begin: ESC E + setup PCL + *b1030m no fim
    auto begin_str = std::string(begin.begin(), begin.end());
    EXPECT_NE(begin_str.find("\x1B" "E\x1B&l"), std::string::npos);
    EXPECT_NE(begin_str.find("\x1B*b1030m"), std::string::npos);
    // End: 1030M FF EOJ
    auto end_str = std::string(end.begin(), end.end());
    EXPECT_NE(end_str.find("1030M\x0C"), std::string::npos);
}

TEST(BrotherBlockEncoderTest, BlockHeaderFormat) {
    constexpr std::size_t LINE_BYTES = 8;
    constexpr std::size_t LINES_PER_BAND = 128;
    BrotherBlockEncoder enc(LINE_BYTES);
    (void)enc.begin_stream();
    std::vector<std::uint8_t> data(LINE_BYTES * LINES_PER_BAND, 0);
    auto out = enc.process_chunk(data);

    std::string s(out.begin(), out.end());
    std::regex re("(\\d+)w");
    std::smatch m;
    ASSERT_TRUE(std::regex_search(s, m, re));
    int N = std::stoi(m[1]);
    EXPECT_EQ(N, 130);
    const auto pos = static_cast<std::size_t>(m.position(0) + m.length(0));
    ASSERT_LE(pos + 2 + 128, out.size());
    EXPECT_EQ(out[pos], 0x00U);
    EXPECT_EQ(out[pos + 1], 0x80U);
    for (std::size_t i = 0; i < 128; ++i) {
        EXPECT_EQ(out[pos + 2 + i], 0xFFU);
    }
}

// ============================================================
// E11.1.2 - JobConfig PJL SET commands
// ============================================================

TEST(BrotherBlockEncoderJobConfigTest, EmitsCopiesWhenSet) {
    JobConfig cfg;
    cfg.copies = 5;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET COPY = 5"));
}

TEST(BrotherBlockEncoderJobConfigTest, OmitsCopiesWhenUnset) {
    JobConfig cfg;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_FALSE(contains_seq(bytes, "@PJL SET COPY"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsResolution300) {
    JobConfig cfg;
    cfg.resolution = 300;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET RESOLUTION = 300"));
}

// MEM.3.1 — coerencia PCL/PJL a 300 dpi. O PJL ja respeitava
// config_.resolution; os comandos PCL (&u..D / *t..R) eram hardcoded 600.
// Sem este fix, cair pra 300 produz PJL=300 + PCL=600 = stream incoerente.
TEST(BrotherBlockEncoderJobConfigTest, EmitsPclResolution300) {
    JobConfig cfg;
    cfg.resolution = 300;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "\x1B&u300D"));
    EXPECT_TRUE(contains_seq(bytes, "\x1B*t300R"));
    // E NAO os de 600 (coerencia: so um par de comandos de resolucao no PCL).
    EXPECT_FALSE(contains_seq(bytes, "\x1B&u600D"));
    EXPECT_FALSE(contains_seq(bytes, "\x1B*t600R"));
}

// MEM.3.1 — protege o golden: default (sem config) e 600 explicito devem
// emitir EXATAMENTE os bytes PCL atuais (&u600D / *t600R), sem regressao.
TEST(BrotherBlockEncoderJobConfigTest, EmitsPclResolution600ByDefault) {
    BrotherBlockEncoder enc(8, "test.txt");  // sem resolution -> default 600
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "\x1B&u600D"));
    EXPECT_TRUE(contains_seq(bytes, "\x1B*t600R"));
    EXPECT_FALSE(contains_seq(bytes, "\x1B&u300D"));
    EXPECT_FALSE(contains_seq(bytes, "\x1B*t300R"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsPclResolution600WhenExplicit) {
    JobConfig cfg;
    cfg.resolution = 600;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "\x1B&u600D"));
    EXPECT_TRUE(contains_seq(bytes, "\x1B*t600R"));
    EXPECT_FALSE(contains_seq(bytes, "\x1B&u300D"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsPaperLetter) {
    JobConfig cfg;
    cfg.paper = "LETTER";
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET PAPER = LETTER"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsMediaThick) {
    JobConfig cfg;
    cfg.media_type = "THICK";
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET MEDIATYPE = THICK"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsSourceTrayMpTray) {
    JobConfig cfg;
    cfg.source_tray = "MPTRAY";
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET SOURCETRAY = MPTRAY"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsEconomodeOn) {
    JobConfig cfg;
    cfg.economode = true;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET ECONOMODE = ON"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsRightMargin) {
    JobConfig cfg;
    cfg.right_margin = 240U;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET RIGHTMARGIN = 240"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsAutoSleep) {
    JobConfig cfg;
    cfg.auto_sleep = 5U;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET AUTOSLEEP = 5"));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsLoginUserAndDriverId) {
    JobConfig cfg;
    cfg.login_user = "petrus";
    cfg.driver_id = "brhll1222d-1.0";
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET LOGINUSER=\"petrus\""));
    EXPECT_TRUE(contains_seq(bytes, "@PJL JOBSETTINGLOG DRIVER = \"brhll1222d-1.0\""));
}

TEST(BrotherBlockEncoderJobConfigTest, EojUsesJobNameFromConfig) {
    JobConfig cfg;
    cfg.job_name = "MeuJob123";
    BrotherBlockEncoder enc(8, cfg, 128);
    (void)enc.begin_stream();
    auto end = enc.end_stream();
    EXPECT_TRUE(contains_seq(end, "@PJL EOJ NAME=\"MeuJob123\""));
}

TEST(BrotherBlockEncoderJobConfigTest, EmitsPrintLogWhenMetadataPresent) {
    JobConfig cfg;
    cfg.login_user = "petrus";
    cfg.nodename = "fedora";
    cfg.printlog_timestamp = "Wed,06 May 2026 09:15:32";
    cfg.jobtime = "20260506091532";
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL PRINTLOG ITEM = 1,PRINTER"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL PRINTLOG ITEM = 2,Wed,06 May 2026 09:15:32"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL PRINTLOG ITEM = 3,petrus"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL PRINTLOG ITEM = 4,fedora"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET JOBTIME = 20260506091532"));
}

TEST(BrotherBlockEncoderJobConfigTest, OmitsPrintLogWhenNoMetadata) {
    JobConfig cfg;
    BrotherBlockEncoder enc(8, cfg, 128);
    auto bytes = enc.begin_stream();
    EXPECT_FALSE(contains_seq(bytes, "@PJL PRINTLOG ITEM"));
    EXPECT_FALSE(contains_seq(bytes, "@PJL SET JOBTIME"));
}

TEST(BrotherBlockEncoderJobConfigTest, DefaultsCoverEssentials) {
    // Sem JobConfig customizada, defaults preencham campos críticos.
    BrotherBlockEncoder enc(8, "test.txt");
    auto bytes = enc.begin_stream();
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET RESOLUTION = 600"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET ECONOMODE = OFF"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET SOURCETRAY = TRAY1"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET MEDIATYPE = REGULAR"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET ORIENTATION = PORTRAIT"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET PAGEPROTECT = AUTO"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL SET STRINGCODESET=UTF8"));
}
