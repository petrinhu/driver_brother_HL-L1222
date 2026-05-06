#include "infra/encoders/Mode9PclEncoder.hpp"
#include "infra/encoders/Mode9Codec.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

namespace {

constexpr std::size_t LINE_BYTES = 8;

bool contains_seq(const std::vector<std::uint8_t>& haystack,
                  const std::string& needle) {
    return std::search(haystack.begin(), haystack.end(),
                       needle.begin(), needle.end()) != haystack.end();
}

bool starts_with(const std::vector<std::uint8_t>& haystack,
                 const std::string& needle) {
    if (haystack.size() < needle.size()) return false;
    return std::equal(needle.begin(), needle.end(), haystack.begin());
}

bool ends_with(const std::vector<std::uint8_t>& haystack,
               const std::string& needle) {
    if (haystack.size() < needle.size()) return false;
    return std::equal(needle.rbegin(), needle.rend(), haystack.rbegin());
}

}  // namespace

TEST(Mode9PclEncoderTest, BeginStreamEmitsPjlAndPclSetup) {
    Mode9PclEncoder enc(LINE_BYTES);
    auto bytes = enc.begin_stream();
    ASSERT_FALSE(bytes.empty());
    EXPECT_TRUE(starts_with(bytes, "\x1B%-12345X"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL JOB"));
    EXPECT_TRUE(contains_seq(bytes, "@PJL ENTER LANGUAGE=PCL"));
    // PCL reset (ESC E)
    EXPECT_TRUE(contains_seq(bytes, "\x1B" "E"));
    // Compression mode 9
    EXPECT_TRUE(contains_seq(bytes, "\x1B*b9M"));
    // Start raster graphics
    EXPECT_TRUE(contains_seq(bytes, "\x1B*r1A"));
}

TEST(Mode9PclEncoderTest, EndStreamEmitsPclEndAndPjlFooter) {
    Mode9PclEncoder enc(LINE_BYTES);
    (void)enc.begin_stream();
    auto bytes = enc.end_stream();
    EXPECT_TRUE(contains_seq(bytes, "\x1B*rC"));
    EXPECT_TRUE(ends_with(bytes, "\x1B%-12345X"));
}

TEST(Mode9PclEncoderTest, ProcessChunkEmitsRasterRowEveryLine) {
    Mode9PclEncoder enc(LINE_BYTES);
    (void)enc.begin_stream();
    // exactly one line of source bytes
    std::vector<std::uint8_t> line(LINE_BYTES, 0xAA);
    auto out = enc.process_chunk(line);
    // Row command \x1B*b<N>W must appear
    EXPECT_TRUE(contains_seq(out, "\x1B*b"));
    EXPECT_TRUE(contains_seq(out, "W"));
}

TEST(Mode9PclEncoderTest, PartialLinesAreBuffered) {
    Mode9PclEncoder enc(LINE_BYTES);
    (void)enc.begin_stream();
    std::vector<std::uint8_t> half(LINE_BYTES / 2, 0xFF);
    auto out1 = enc.process_chunk(half);
    EXPECT_TRUE(out1.empty());  // not enough yet
    auto out2 = enc.process_chunk(half);
    EXPECT_FALSE(out2.empty());
    EXPECT_TRUE(contains_seq(out2, "\x1B*b"));
}

TEST(Mode9PclEncoderTest, RoundtripDecodableViaMode9Codec) {
    // Encode a short raster of 3 lines, then extract Mode9 payloads from
    // the *b<N>W commands and confirm Mode9Codec decodes them back to source.
    Mode9PclEncoder enc(LINE_BYTES);
    std::vector<std::vector<std::uint8_t>> lines = {
        {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07},
        {0x00, 0x01, 0x02, 0x03, 0xFF, 0xFE, 0xFD, 0xFC},
        {0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA},
    };
    std::vector<std::uint8_t> out;
    auto begin = enc.begin_stream();
    out.insert(out.end(), begin.begin(), begin.end());
    for (const auto& line : lines) {
        auto chunk = enc.process_chunk(line);
        out.insert(out.end(), chunk.begin(), chunk.end());
    }
    auto end = enc.end_stream();
    out.insert(out.end(), end.begin(), end.end());

    // Walk output, parse \x1B*b<N>W<data> commands
    std::vector<std::uint8_t> seed(LINE_BYTES, 0);
    std::size_t i = 0;
    int decoded_lines = 0;
    while (i + 4 < out.size()) {
        if (out[i] == 0x1B && out[i + 1] == '*' && out[i + 2] == 'b') {
            // Read decimal N until 'W'
            std::size_t j = i + 3;
            std::string num;
            while (j < out.size() && std::isdigit(out[j])) {
                num.push_back(static_cast<char>(out[j]));
                ++j;
            }
            if (j >= out.size() || out[j] != 'W') {
                ++i; continue;
            }
            std::size_t n = num.empty() ? 0 : std::stoul(num);
            std::size_t data_start = j + 1;
            if (data_start + n > out.size()) break;
            std::span<const std::uint8_t> payload(out.data() + data_start, n);
            auto decoded = Mode9Codec::decode_line(payload, seed, LINE_BYTES);
            ASSERT_EQ(decoded, lines[decoded_lines]);
            seed = decoded;
            ++decoded_lines;
            i = data_start + n;
        } else {
            ++i;
        }
    }
    EXPECT_EQ(decoded_lines, static_cast<int>(lines.size()));
}
