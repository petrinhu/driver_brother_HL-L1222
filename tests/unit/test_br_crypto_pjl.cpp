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

TEST(BrCryptoPjlSha256, EmptyInputKnownDigest) {
    // SHA-256("") = e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
    const auto d = BrCryptoPjl::sha256({});
    EXPECT_EQ(hex(d),
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(BrCryptoPjlSha256, AbcKnownDigest) {
    // SHA-256("abc") = ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
    const auto d = BrCryptoPjl::sha256(bytes("abc"));
    EXPECT_EQ(hex(d),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST(BrCryptoPjlEkek1Password, HardcodedBytesPresentAndCorrect) {
    const auto pw = BrCryptoPjl::ekek1_password();
    EXPECT_EQ(pw.size(), 64U);
    // Primeiros 8 bytes byte-exato do DAT_100a8150.
    EXPECT_EQ(pw[0], 0x1e);
    EXPECT_EQ(pw[1], 0x37);
    EXPECT_EQ(pw[2], 0x39);
    EXPECT_EQ(pw[3], 0x9f);
    EXPECT_EQ(pw[4], 0x2e);
    EXPECT_EQ(pw[5], 0xca);
    EXPECT_EQ(pw[6], 0x65);
    EXPECT_EQ(pw[7], 0x8b);
    // Últimos 4 do blob 64B.
    EXPECT_EQ(pw[60], 0x0c);
    EXPECT_EQ(pw[61], 0xa4);
    EXPECT_EQ(pw[62], 0x6a);
    EXPECT_EQ(pw[63], 0x23);
}

TEST(BrCryptoPjlKdf, DeriveKeysProducesKeyIvAad) {
    const auto pw = BrCryptoPjl::ekek1_password();
    std::vector<std::uint8_t> blob(128, 0x55);
    // Item com 3 slices DIFERENTES, senão 3 SHA-256 com mesmos inputs
    // produzem mesmos outputs.
    std::vector<std::uint8_t> item(96);
    for (std::size_t i = 0; i < 32; ++i) {
        item[i] = 0xA0;
        item[32 + i] = 0xB1;
        item[64 + i] = 0xC2;
    }
    const auto d = BrCryptoPjl::derive_keys(pw, blob, item);
    EXPECT_EQ(d.key.size(), 32U);
    EXPECT_EQ(d.iv.size(), 12U);
    EXPECT_EQ(d.aad.size(), 32U);
    // Determinístico: re-execute deve produzir mesmo output.
    const auto d2 = BrCryptoPjl::derive_keys(pw, blob, item);
    EXPECT_EQ(d.key, d2.key);
    EXPECT_EQ(d.iv, d2.iv);
    EXPECT_EQ(d.aad, d2.aad);
    // Material diferente entre os 3 (3 SHA-256 com slices diferentes).
    EXPECT_NE(std::vector<std::uint8_t>(d.key.begin(), d.key.begin() + 12), d.iv);
}

TEST(BrCryptoPjlKdf, RejectsBadBlobSize) {
    const auto pw = BrCryptoPjl::ekek1_password();
    std::vector<std::uint8_t> blob(64);  // wrong size (deve ser 128)
    std::vector<std::uint8_t> item(96);
    const auto d = BrCryptoPjl::derive_keys(pw, blob, item);
    EXPECT_TRUE(d.key.empty());
}

TEST(BrCryptoPjlKdf, RejectsBadItemSize) {
    const auto pw = BrCryptoPjl::ekek1_password();
    std::vector<std::uint8_t> blob(128);
    std::vector<std::uint8_t> item(32);  // wrong size (deve ser 96)
    const auto d = BrCryptoPjl::derive_keys(pw, blob, item);
    EXPECT_TRUE(d.key.empty());
}

TEST(BrCryptoPjlAesGcm, EncryptDecryptRoundtripPreservesPlaintext) {
    std::vector<std::uint8_t> key(32, 0x42);
    std::vector<std::uint8_t> iv(12, 0x77);
    std::vector<std::uint8_t> aad(32, 0xBE);
    const auto pt = bytes("brhll1222 EDPK GCM vector 0001");
    const auto ct = BrCryptoPjl::aes_gcm_encrypt(pt, key, iv, aad);
    ASSERT_GT(ct.size(), pt.size());  // ciphertext + tag 16B
    EXPECT_EQ(ct.size(), pt.size() + 16);
    const auto rt = BrCryptoPjl::aes_gcm_decrypt(ct, key, iv, aad);
    EXPECT_EQ(rt, pt);
}

TEST(BrCryptoPjlAesGcm, DecryptDetectsTamperedTag) {
    std::vector<std::uint8_t> key(32, 0x11);
    std::vector<std::uint8_t> iv(12, 0x22);
    std::vector<std::uint8_t> aad{};
    const auto pt = bytes("authenticated payload");
    auto ct = BrCryptoPjl::aes_gcm_encrypt(pt, key, iv, aad);
    ct.back() ^= 0x01;  // flip last bit do tag
    const auto rt = BrCryptoPjl::aes_gcm_decrypt(ct, key, iv, aad);
    EXPECT_TRUE(rt.empty());
}

TEST(BrCryptoPjlAesGcm, DecryptDetectsTamperedAad) {
    std::vector<std::uint8_t> key(32, 0x33);
    std::vector<std::uint8_t> iv(12, 0x44);
    std::vector<std::uint8_t> aad{0x01, 0x02, 0x03};
    const auto pt = bytes("payload");
    const auto ct = BrCryptoPjl::aes_gcm_encrypt(pt, key, iv, aad);
    std::vector<std::uint8_t> bad_aad{0x01, 0x02, 0x04};
    const auto rt = BrCryptoPjl::aes_gcm_decrypt(ct, key, iv, bad_aad);
    EXPECT_TRUE(rt.empty());
}

TEST(BrCryptoPjlAesGcm, RejectsShortInputForDecrypt) {
    std::vector<std::uint8_t> key(32, 0x55);
    std::vector<std::uint8_t> iv(12, 0x66);
    std::vector<std::uint8_t> short_in(8);  // < 16 bytes tag
    const auto rt = BrCryptoPjl::aes_gcm_decrypt(short_in, key, iv, {});
    EXPECT_TRUE(rt.empty());
}

TEST(BrCryptoPjlWire, BuildAndParseRoundtrip) {
    BrCryptoPjl::CryptopjlWire w;
    w.challenge_header.assign(BrCryptoPjl::kChallengeHeaderBytes, 0xAB);
    w.chunks.push_back(std::vector<std::uint8_t>(16, 0xCD));
    w.chunks.push_back(std::vector<std::uint8_t>(32, 0xEF));
    const auto wire = BrCryptoPjl::build_cryptopjl_wire(w);
    ASSERT_FALSE(wire.empty());
    // Wire deve conter o marker ENTER + UEL escape.
    const std::string s(wire.begin(), wire.end());
    EXPECT_NE(s.find("@PJL ENTER LANGUAGE=CRYPTOPJL"), std::string::npos);
    EXPECT_NE(s.find("\x1B%-12345X"), std::string::npos);
    // Parse de volta.
    const auto parsed = BrCryptoPjl::parse_cryptopjl_wire(wire);
    EXPECT_EQ(parsed.challenge_header, w.challenge_header);
    ASSERT_EQ(parsed.chunks.size(), 2U);
    EXPECT_EQ(parsed.chunks[0], w.chunks[0]);
    EXPECT_EQ(parsed.chunks[1], w.chunks[1]);
}

TEST(BrCryptoPjlWire, BuildRejectsBadHeaderSize) {
    BrCryptoPjl::CryptopjlWire w;
    w.challenge_header.assign(64, 0x00);  // wrong (deve ser 128)
    const auto wire = BrCryptoPjl::build_cryptopjl_wire(w);
    EXPECT_TRUE(wire.empty());
}

TEST(BrCryptoPjlWire, ParseEmptyReturnsEmpty) {
    const auto parsed = BrCryptoPjl::parse_cryptopjl_wire({});
    EXPECT_TRUE(parsed.challenge_header.empty());
    EXPECT_TRUE(parsed.chunks.empty());
}

TEST(BrCryptoPjlWire, ParseMissingEnterMarkerReturnsEmpty) {
    const std::string s = "garbage data without ENTER LANGUAGE marker";
    const auto parsed = BrCryptoPjl::parse_cryptopjl_wire(
        std::vector<std::uint8_t>(s.begin(), s.end()));
    EXPECT_TRUE(parsed.challenge_header.empty());
}

TEST(BrCryptoPjlWire, ConstantsMatchSpec) {
    EXPECT_EQ(BrCryptoPjl::kChallengeHeaderBytes, 128U);
    EXPECT_EQ(BrCryptoPjl::kChunkMaxBytes, 0x1070U);
    EXPECT_EQ(BrCryptoPjl::kChunkOverheadBytes, 0x70U);
}

TEST(BrCryptoPjlIntegration, EkekDeriveRoundtripEndToEnd) {
    // Simula full path: password ekek1 + SHA-256 KDF + AES-256-GCM
    // roundtrip. Não valida contra EDPK real (aguarda test vector
    // capturado em Windows), mas confirma pipeline interno coerente.
    const auto pw = BrCryptoPjl::ekek1_password();
    std::vector<std::uint8_t> blob(128);
    std::vector<std::uint8_t> item(96);
    for (std::size_t i = 0; i < blob.size(); ++i) blob[i] = static_cast<std::uint8_t>(i);
    for (std::size_t i = 0; i < item.size(); ++i) item[i] = static_cast<std::uint8_t>(i * 3);
    const auto d = BrCryptoPjl::derive_keys(pw, blob, item);
    ASSERT_EQ(d.key.size(), 32U);

    const auto pt = bytes("EDPK Auth*Item TLV payload skeleton 1234567890");
    const auto ct = BrCryptoPjl::aes_gcm_encrypt(pt, d.key, d.iv, d.aad);
    ASSERT_FALSE(ct.empty());
    const auto rt = BrCryptoPjl::aes_gcm_decrypt(ct, d.key, d.iv, d.aad);
    EXPECT_EQ(rt, pt);
}
