#include "infra/encoders/Mode9Codec.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <random>
#include <span>
#include <vector>

namespace {

std::vector<std::uint8_t>
roundtrip(const std::vector<std::uint8_t>& source,
          const std::vector<std::uint8_t>& seed) {
    auto encoded = Mode9Codec::encode_line(source, seed);
    if (encoded.empty()) {
        return {};  // limite de comandos atingido; caller deve tratar
    }
    return Mode9Codec::decode_line(encoded, seed, source.size());
}

}  // namespace

TEST(Mode9CodecTest, EmptySourceProducesValidEncoding) {
    std::vector<std::uint8_t> empty;
    auto encoded = Mode9Codec::encode_line(empty, empty);
    ASSERT_FALSE(encoded.empty());
    EXPECT_EQ(encoded[0], 0U);  // zero comandos
    auto decoded = Mode9Codec::decode_line(encoded, empty, 0);
    EXPECT_EQ(decoded, empty);
}

TEST(Mode9CodecTest, IdenticalSourceAndSeedProducesEmptyCommands) {
    std::vector<std::uint8_t> line(64, 0xAA);
    auto encoded = Mode9Codec::encode_line(line, line);
    ASSERT_FALSE(encoded.empty());
    EXPECT_EQ(encoded[0], 0U);  // nenhum comando emitido
    auto decoded = Mode9Codec::decode_line(encoded, line, line.size());
    EXPECT_EQ(decoded, line);
}

TEST(Mode9CodecTest, RoundtripFromZeroSeed) {
    std::vector<std::uint8_t> seed(32, 0);
    std::vector<std::uint8_t> source = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x00, 0x00, 0xFF, 0xFE, 0xFD, 0xFC, 0x00, 0x00,
        0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00, 0x00,
        0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80,
    };
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, RoundtripSolidBlackOverWhiteSeed) {
    std::vector<std::uint8_t> seed(100, 0x00);
    std::vector<std::uint8_t> source(100, 0xFF);
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, RoundtripLargeOffsetExercisesOverflow) {
    // 300 bytes idênticos ao seed (offset > 255 dispara overflow byte)
    std::vector<std::uint8_t> seed(400, 0xAA);
    std::vector<std::uint8_t> source = seed;
    // Modifica só posição 300+ para forçar offset grande
    source[300] = 0xBB;
    source[301] = 0xCC;
    source[302] = 0xDD;
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, RoundtripLongDifferenceExercisesCountOverflow) {
    // Toda a linha difere (cnt > 255 dispara overflow byte)
    std::vector<std::uint8_t> seed(500, 0x00);
    std::vector<std::uint8_t> source(500);
    for (std::size_t i = 0; i < source.size(); ++i) {
        source[i] = static_cast<std::uint8_t>(i & 0xFF);
    }
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, RoundtripAlternatingPattern) {
    std::vector<std::uint8_t> seed(64, 0x55);
    std::vector<std::uint8_t> source(64);
    for (std::size_t i = 0; i < source.size(); ++i) {
        source[i] = (i & 1) ? 0x55 : 0xAA;
    }
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, RoundtripGradient) {
    std::vector<std::uint8_t> seed(256, 0);
    std::vector<std::uint8_t> source(256);
    for (std::size_t i = 0; i < source.size(); ++i) {
        source[i] = static_cast<std::uint8_t>(i);
    }
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, RoundtripWithShorterSeedZeroPads) {
    std::vector<std::uint8_t> seed = {0x10, 0x20, 0x30};
    std::vector<std::uint8_t> source = {0x10, 0x20, 0x30, 0xAA, 0xBB, 0xCC};
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, PropertyTestRandomLines) {
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> byte_dist(0, 255);
    std::uniform_int_distribution<int> len_dist(1, 1024);

    int passed = 0, skipped = 0;
    for (int trial = 0; trial < 200; ++trial) {
        const std::size_t n = static_cast<std::size_t>(len_dist(rng));
        std::vector<std::uint8_t> seed(n), source(n);
        for (std::size_t i = 0; i < n; ++i) {
            seed[i] = static_cast<std::uint8_t>(byte_dist(rng));
            // 70% das vezes copia seed (cria runs grandes de match)
            source[i] = (byte_dist(rng) < 180)
                         ? seed[i]
                         : static_cast<std::uint8_t>(byte_dist(rng));
        }
        auto encoded = Mode9Codec::encode_line(source, seed);
        if (encoded.empty()) {
            // limite 252 comandos; teste skippado nesta iteração
            ++skipped;
            continue;
        }
        auto decoded = Mode9Codec::decode_line(encoded, seed, source.size());
        ASSERT_EQ(decoded, source) << "trial=" << trial << " n=" << n;
        ++passed;
    }
    // pelo menos 90% dos trials devem passar pelo encoder sem hit no
    // limite de comandos
    EXPECT_GE(passed, 180) << "skipped=" << skipped;
}

TEST(Mode9CodecTest, RoundtripFirstLineFromEmptySeedAllZeros) {
    // Caso típico: primeira linha do job, seed vazio
    std::vector<std::uint8_t> seed;
    std::vector<std::uint8_t> source(128, 0);
    auto decoded = roundtrip(source, seed);
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, AllZerosLineEncodesToSingleFFByte) {
    // Brother sentinel: linha 100% zeros = 1 byte 0xFF.
    // Confirmado byte-exato em tests/fixtures/usb/brother_official_print.bin.
    std::vector<std::uint8_t> source(128, 0);
    std::vector<std::uint8_t> seed(128, 0xAA);
    auto encoded = Mode9Codec::encode_line(source, seed);
    ASSERT_EQ(encoded.size(), 1U);
    EXPECT_EQ(encoded[0], 0xFFU);
    auto decoded = Mode9Codec::decode_line(encoded, seed, source.size());
    EXPECT_EQ(decoded, source);
}

TEST(Mode9CodecTest, AllZerosWithZeroSeedShortcut) {
    std::vector<std::uint8_t> source(64, 0);
    std::vector<std::uint8_t> seed(64, 0);
    auto encoded = Mode9Codec::encode_line(source, seed);
    ASSERT_EQ(encoded.size(), 1U);
    EXPECT_EQ(encoded[0], 0xFFU);
}
