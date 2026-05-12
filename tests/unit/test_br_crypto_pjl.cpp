// Testes do codec EDPK Brother — partes implementáveis sem decompile
// completo de CryptoUtil.dll. Cobre:
//   - MD5 hash via libcrypto (resultado conhecido).
//   - AES-256-CBC encrypt/decrypt roundtrip.
//   - check_model_code helper.
//   - decrypt/encrypt EDPK retornam NotImplemented enquanto spec
//     byte-exata não estiver disponível.

#include "../../src/infra/crypto/BrCryptoPjl.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

using brhll1222::crypto::BrCryptoPjl;
using brhll1222::crypto::CryptoError;
using brhll1222::crypto::EdpkContainer;

namespace {

std::vector<std::uint8_t> bytes(const std::string& s) {
    return {s.begin(), s.end()};
}

std::string hex(const std::vector<std::uint8_t>& v) {
    static const char* h = "0123456789abcdef";
    std::string out;
    out.reserve(v.size() * 2);
    for (auto b : v) {
        out.push_back(h[b >> 4]);
        out.push_back(h[b & 0x0F]);
    }
    return out;
}

}  // namespace

TEST(BrCryptoPjlMd5, EmptyInputProducesKnownDigest) {
    // MD5 do string vazio é d41d8cd98f00b204e9800998ecf8427e.
    const auto d = BrCryptoPjl::md5({});
    EXPECT_EQ(hex(d), "d41d8cd98f00b204e9800998ecf8427e");
}

TEST(BrCryptoPjlMd5, AbcProducesKnownDigest) {
    // MD5("abc") = 900150983cd24fb0d6963f7d28e17f72.
    const auto d = BrCryptoPjl::md5(bytes("abc"));
    EXPECT_EQ(hex(d), "900150983cd24fb0d6963f7d28e17f72");
}

TEST(BrCryptoPjlMd5, BrotherChallengeStringDigest) {
    // MD5("ekek1") = nada conhecido publicamente; verifica apenas 16 B.
    const auto d = BrCryptoPjl::md5(bytes("ekek1"));
    EXPECT_EQ(d.size(), 16U);
}

TEST(BrCryptoPjlAes, CbcRoundtripPreservesPlaintext) {
    const auto pt = bytes("brhll1222 EDPK testvector 0001");
    std::vector<std::uint8_t> key(32, 0x42);
    std::vector<std::uint8_t> iv(16, 0x77);
    const auto ct = BrCryptoPjl::aes_cbc_encrypt(pt, key, iv);
    ASSERT_FALSE(ct.empty());
    EXPECT_NE(ct, pt);
    const auto rt = BrCryptoPjl::aes_cbc_decrypt(ct, key, iv);
    EXPECT_EQ(rt, pt);
}

TEST(BrCryptoPjlAes, RejectsWrongKeyLength) {
    const auto pt = bytes("hi");
    std::vector<std::uint8_t> short_key(16, 0x01);
    std::vector<std::uint8_t> iv(16, 0x00);
    const auto ct = BrCryptoPjl::aes_cbc_encrypt(pt, short_key, iv);
    EXPECT_TRUE(ct.empty());
}

TEST(BrCryptoPjlAes, RejectsWrongIvLength) {
    const auto pt = bytes("hi");
    std::vector<std::uint8_t> key(32, 0x01);
    std::vector<std::uint8_t> short_iv(8, 0x00);
    const auto ct = BrCryptoPjl::aes_cbc_encrypt(pt, key, short_iv);
    EXPECT_TRUE(ct.empty());
}

TEST(BrCryptoPjlModelCheck, MatchAndMismatch) {
    EdpkContainer c;
    c.model_code = "HL-L1222";
    EXPECT_TRUE(BrCryptoPjl::check_model_code(c, "HL-L1222"));
    EXPECT_FALSE(BrCryptoPjl::check_model_code(c, "MFC-L9570CDW"));
}

TEST(BrCryptoPjlSkeleton, DecryptReturnsNotImplemented) {
    BrCryptoPjl codec;
    EdpkContainer out;
    const auto rc = codec.decrypt_edpk_ekek1({0x00, 0x01, 0x02}, "pwd", out);
    EXPECT_EQ(rc, CryptoError::NotImplemented);
}

TEST(BrCryptoPjlSkeleton, ReencryptReturnsNotImplemented) {
    BrCryptoPjl codec;
    EdpkContainer in;
    std::vector<std::uint8_t> out;
    const auto rc = codec.reencrypt_edpk_ekek3(in, "new", out);
    EXPECT_EQ(rc, CryptoError::NotImplemented);
}

TEST(BrCryptoPjlIntegrity, EmptyHashFailsCheck) {
    BrCryptoPjl codec;
    EdpkContainer c;
    EXPECT_FALSE(codec.check_integrity(c));
}
