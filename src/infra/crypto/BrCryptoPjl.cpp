#include "BrCryptoPjl.hpp"

#include <openssl/evp.h>
#include <openssl/md5.h>
#include <openssl/sha.h>

#include <array>
#include <cstring>

namespace brhll1222 {
namespace crypto {

namespace {

// Password ekek1 hardcoded extraída de Brother CryptoUtil.dll @
// DAT_100a8150 (64 bytes). Documentado em
// docs/research/cryptopjl_protocol.md.
constexpr std::array<std::uint8_t, 64> kEkek1Password = {
    0x1e, 0x37, 0x39, 0x9f, 0x2e, 0xca, 0x65, 0x8b,
    0xe0, 0xc2, 0x24, 0x40, 0x03, 0x93, 0xd6, 0x21,
    0x75, 0xd3, 0xff, 0x30, 0xff, 0xbe, 0xc8, 0x79,
    0x8d, 0x58, 0x21, 0x58, 0x7d, 0x04, 0x8e, 0x01,
    0xb7, 0x51, 0x31, 0x31, 0x77, 0x5f, 0x4d, 0x4c,
    0x0c, 0x24, 0x74, 0xf7, 0x66, 0x34, 0x4b, 0x8e,
    0xc7, 0x47, 0x33, 0x8d, 0xce, 0x67, 0x3b, 0x5e,
    0xec, 0xff, 0xdb, 0xa5, 0x0c, 0xa4, 0x6a, 0x23,
};

}  // namespace

BrCryptoPjl::BrCryptoPjl() = default;
BrCryptoPjl::~BrCryptoPjl() = default;

std::vector<std::uint8_t> BrCryptoPjl::md5(
    const std::vector<std::uint8_t>& data) {
    std::vector<std::uint8_t> digest(16);
    // Usa EVP API (não-deprecated em OpenSSL 3.x) em vez de MD5_* direto.
    const EVP_MD* md = EVP_md5();
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (ctx == nullptr) {
        return {};
    }
    unsigned int len = 0;
    if (EVP_DigestInit_ex(ctx, md, nullptr) != 1
        || EVP_DigestUpdate(ctx, data.data(), data.size()) != 1
        || EVP_DigestFinal_ex(ctx, digest.data(), &len) != 1) {
        EVP_MD_CTX_free(ctx);
        return {};
    }
    EVP_MD_CTX_free(ctx);
    digest.resize(len);
    return digest;
}

namespace {

std::vector<std::uint8_t> aes_cbc_op(
    const std::vector<std::uint8_t>& input,
    const std::vector<std::uint8_t>& key32,
    const std::vector<std::uint8_t>& iv16,
    int do_encrypt) {
    if (key32.size() != 32 || iv16.size() != 16) {
        return {};
    }
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (ctx == nullptr) {
        return {};
    }
    if (EVP_CipherInit_ex(ctx, EVP_aes_256_cbc(), nullptr,
                          key32.data(), iv16.data(), do_encrypt) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    std::vector<std::uint8_t> out(input.size() + 16);
    int out_len = 0;
    int final_len = 0;
    if (EVP_CipherUpdate(ctx, out.data(), &out_len,
                         input.data(),
                         static_cast<int>(input.size())) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    if (EVP_CipherFinal_ex(ctx, out.data() + out_len, &final_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    EVP_CIPHER_CTX_free(ctx);
    out.resize(static_cast<std::size_t>(out_len + final_len));
    return out;
}

}  // namespace

std::vector<std::uint8_t> BrCryptoPjl::aes_cbc_encrypt(
    const std::vector<std::uint8_t>& plaintext,
    const std::vector<std::uint8_t>& key32,
    const std::vector<std::uint8_t>& iv16) {
    return aes_cbc_op(plaintext, key32, iv16, 1);
}

std::vector<std::uint8_t> BrCryptoPjl::aes_cbc_decrypt(
    const std::vector<std::uint8_t>& ciphertext,
    const std::vector<std::uint8_t>& key32,
    const std::vector<std::uint8_t>& iv16) {
    return aes_cbc_op(ciphertext, key32, iv16, 0);
}

CryptoError BrCryptoPjl::decrypt_edpk_ekek1(
    const std::vector<std::uint8_t>& /*blob*/,
    const std::string& /*password*/,
    EdpkContainer& /*out*/) {
    // Spec proprietária Brother:
    //   1. Parse header (offset/length aguardam decompile estática
    //      de CryptoUtil.dll::decryptopjl_ekek1 via Ghidra).
    //   2. KDF: provável MD5(password || salt || "ekek1") truncado para
    //      256 bits (AES-256) ou 128 bits (AES-128). Confirmar via
    //      Ghidra.
    //   3. AES-CBC decrypt do payload (aes_cbc_decrypt já está pronto).
    //   4. Parse TLV de AuthItem* (type tag + length + payload).
    //   5. Validate AuthPjlHash via md5().
    return CryptoError::NotImplemented;
}

CryptoError BrCryptoPjl::reencrypt_edpk_ekek3(
    const EdpkContainer& /*in*/,
    const std::string& /*new_password*/,
    std::vector<std::uint8_t>& /*out*/) {
    // Spec proprietária Brother:
    //   1. Serializar AuthItem* em TLV.
    //   2. Gerar novo challenge "ekek3" salt.
    //   3. KDF (mesma observação acima, com "ekek3" em vez de "ekek1").
    //   4. AES-CBC encrypt do payload.
    //   5. Emitir header + payload + hash MD5.
    return CryptoError::NotImplemented;
}

bool BrCryptoPjl::check_model_code(
    const EdpkContainer& c, const std::string& model) {
    return c.model_code == model;
}

bool BrCryptoPjl::check_integrity(const EdpkContainer& c) {
    if (c.pjl_hash.empty()) {
        return false;
    }
    // Recomputa MD5 sobre serialização canônica dos items e compara.
    // Implementação real depende de spec exata de quais bytes entram no
    // hash (provável: items concatenados em ordem fixa, sem o próprio
    // hash). Skeleton retorna false enquanto spec exata não estiver
    // decifrada.
    return false;
}

std::vector<std::uint8_t> BrCryptoPjl::sha256(
    const std::vector<std::uint8_t>& data) {
    std::vector<std::uint8_t> digest(32);
    const EVP_MD* md = EVP_sha256();
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (ctx == nullptr) {
        return {};
    }
    unsigned int len = 0;
    if (EVP_DigestInit_ex(ctx, md, nullptr) != 1
        || EVP_DigestUpdate(ctx, data.data(), data.size()) != 1
        || EVP_DigestFinal_ex(ctx, digest.data(), &len) != 1) {
        EVP_MD_CTX_free(ctx);
        return {};
    }
    EVP_MD_CTX_free(ctx);
    digest.resize(len);
    return digest;
}

std::vector<std::uint8_t> BrCryptoPjl::ekek1_password() {
    return {kEkek1Password.begin(), kEkek1Password.end()};
}

BrCryptoPjl::DerivedKeys BrCryptoPjl::derive_keys(
    const std::vector<std::uint8_t>& password,
    const std::vector<std::uint8_t>& blob_128,
    const std::vector<std::uint8_t>& item_96) {
    DerivedKeys d;
    if (blob_128.size() != 128 || item_96.size() != 96) {
        return d;  // tudo vazio (sinal de erro)
    }
    // 3 SHA-256 sequenciais para key/IV/AAD.
    std::vector<std::uint8_t> tmp;
    const EVP_MD* md = EVP_sha256();
    for (int i = 0; i < 3; ++i) {
        EVP_MD_CTX* ctx = EVP_MD_CTX_new();
        if (ctx == nullptr) {
            return {};
        }
        std::vector<std::uint8_t> out(32);
        unsigned int len = 0;
        if (EVP_DigestInit_ex(ctx, md, nullptr) != 1
            || EVP_DigestUpdate(ctx, password.data(), password.size()) != 1
            || EVP_DigestUpdate(ctx, blob_128.data(), 128) != 1
            || EVP_DigestUpdate(ctx, item_96.data() + (i * 32), 32) != 1
            || EVP_DigestFinal_ex(ctx, out.data(), &len) != 1) {
            EVP_MD_CTX_free(ctx);
            return {};
        }
        EVP_MD_CTX_free(ctx);
        if (i == 0) {
            d.key = std::move(out);
        } else if (i == 1) {
            // GCM IV padrão 12 bytes — Brother usa primeiros 12 do hash 32.
            d.iv.assign(out.begin(), out.begin() + 12);
        } else {
            d.aad = std::move(out);
        }
    }
    return d;
}

namespace {

std::vector<std::uint8_t> aes_gcm_op(
    const std::vector<std::uint8_t>& input,
    const std::vector<std::uint8_t>& key32,
    const std::vector<std::uint8_t>& iv12,
    const std::vector<std::uint8_t>& aad,
    int do_encrypt) {
    if (key32.size() != 32 || iv12.size() != 12) {
        return {};
    }
    constexpr int kTagSize = 16;
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (ctx == nullptr) {
        return {};
    }
    if (EVP_CipherInit_ex(ctx, EVP_aes_256_gcm(), nullptr,
                          nullptr, nullptr, do_encrypt) != 1
        || EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN,
                               static_cast<int>(iv12.size()), nullptr) != 1
        || EVP_CipherInit_ex(ctx, nullptr, nullptr,
                             key32.data(), iv12.data(), do_encrypt) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    int dummy = 0;
    if (!aad.empty()
        && EVP_CipherUpdate(ctx, nullptr, &dummy,
                            aad.data(), static_cast<int>(aad.size())) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    std::vector<std::uint8_t> ct_payload;
    int actual = 0;
    if (do_encrypt == 1) {
        const int in_size = static_cast<int>(input.size());
        ct_payload.resize(static_cast<std::size_t>(in_size));
        if (EVP_CipherUpdate(ctx, ct_payload.data(), &actual,
                             input.data(), in_size) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return {};
        }
        int final_len = 0;
        std::array<std::uint8_t, 16> final_block{};
        if (EVP_CipherFinal_ex(ctx, final_block.data(), &final_len) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return {};
        }
        ct_payload.resize(static_cast<std::size_t>(actual + final_len));
        std::array<std::uint8_t, kTagSize> tag{};
        if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_GET_TAG, kTagSize,
                                tag.data()) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return {};
        }
        EVP_CIPHER_CTX_free(ctx);
        ct_payload.insert(ct_payload.end(), tag.begin(), tag.end());
        return ct_payload;
    }
    // decrypt path: input = ciphertext || tag (16 bytes)
    if (input.size() < kTagSize) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    const std::size_t ct_size = input.size() - kTagSize;
    std::vector<std::uint8_t> pt(ct_size);
    if (EVP_CipherUpdate(ctx, pt.data(), &actual,
                         input.data(), static_cast<int>(ct_size)) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, kTagSize,
                            const_cast<std::uint8_t*>(input.data() + ct_size)) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    int final_len = 0;
    std::array<std::uint8_t, 16> final_block{};
    if (EVP_CipherFinal_ex(ctx, final_block.data(), &final_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};  // auth tag mismatch — input corrompido ou key errada
    }
    EVP_CIPHER_CTX_free(ctx);
    pt.resize(static_cast<std::size_t>(actual + final_len));
    return pt;
}

}  // namespace

std::vector<std::uint8_t> BrCryptoPjl::aes_gcm_encrypt(
    const std::vector<std::uint8_t>& plaintext,
    const std::vector<std::uint8_t>& key32,
    const std::vector<std::uint8_t>& iv12,
    const std::vector<std::uint8_t>& aad) {
    return aes_gcm_op(plaintext, key32, iv12, aad, 1);
}

std::vector<std::uint8_t> BrCryptoPjl::aes_gcm_decrypt(
    const std::vector<std::uint8_t>& ciphertext_with_tag,
    const std::vector<std::uint8_t>& key32,
    const std::vector<std::uint8_t>& iv12,
    const std::vector<std::uint8_t>& aad) {
    return aes_gcm_op(ciphertext_with_tag, key32, iv12, aad, 0);
}

namespace {

int hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Decoder hex tolerante (ignora whitespace/newlines).
std::vector<std::uint8_t> hex_decode(std::string_view s) {
    std::vector<std::uint8_t> out;
    int high = -1;
    for (char c : s) {
        const int n = hex_nibble(c);
        if (n < 0) {
            continue;  // skip whitespace, newline, etc
        }
        if (high < 0) {
            high = n;
        } else {
            out.push_back(static_cast<std::uint8_t>((high << 4) | n));
            high = -1;
        }
    }
    return out;
}

void hex_append(std::string& out, const std::vector<std::uint8_t>& data) {
    constexpr char kHex[] = "0123456789ABCDEF";
    for (auto b : data) {
        out.push_back(kHex[b >> 4]);
        out.push_back(kHex[b & 0x0F]);
    }
}

constexpr std::string_view kEnterMarker = "@PJL ENTER LANGUAGE=CRYPTOPJL";

}  // namespace

BrCryptoPjl::CryptopjlWire BrCryptoPjl::parse_cryptopjl_wire(
    const std::vector<std::uint8_t>& wire) {
    CryptopjlWire out;
    const std::string_view sv(reinterpret_cast<const char*>(wire.data()),
                              wire.size());
    const auto enter_pos = sv.find(kEnterMarker);
    if (enter_pos == std::string_view::npos) {
        return out;
    }
    // Após "@PJL ENTER LANGUAGE=CRYPTOPJL\n", esperamos "01<256 hex chars>01\n"
    auto pos = enter_pos + kEnterMarker.size();
    if (pos < sv.size() && sv[pos] == '\n') {
        pos++;
    }
    // marker "01"
    if (pos + 2 > sv.size() || sv.substr(pos, 2) != "01") {
        return out;
    }
    pos += 2;
    // 256 chars hex = 128 bytes
    if (pos + 256 > sv.size()) {
        return out;
    }
    out.challenge_header = hex_decode(sv.substr(pos, 256));
    if (out.challenge_header.size() != kChallengeHeaderBytes) {
        out.challenge_header.clear();
        return out;
    }
    pos += 256;
    // trailing "01\n"
    if (pos + 2 > sv.size() || sv.substr(pos, 2) != "01") {
        return out;
    }
    pos += 2;
    if (pos < sv.size() && sv[pos] == '\n') {
        pos++;
    }
    // Loop chunks até atingir UEL escape ou fim.
    while (pos < sv.size()) {
        // Cada chunk = uma linha de hex terminada por \n.
        const auto eol = sv.find('\n', pos);
        const auto line_end = (eol == std::string_view::npos) ? sv.size() : eol;
        const std::string_view line = sv.substr(pos, line_end - pos);
        // Detecta UEL fechamento (escape \x1b%-12345X)
        if (line.find("%-12345X") != std::string_view::npos) {
            break;
        }
        auto chunk = hex_decode(line);
        if (!chunk.empty()) {
            out.chunks.push_back(std::move(chunk));
        }
        if (eol == std::string_view::npos) {
            break;
        }
        pos = eol + 1;
    }
    return out;
}

std::vector<std::uint8_t> BrCryptoPjl::build_cryptopjl_wire(
    const CryptopjlWire& w) {
    if (w.challenge_header.size() != kChallengeHeaderBytes) {
        return {};
    }
    std::string s;
    s.reserve(512 + (w.chunks.size() * (kChunkMaxBytes * 2 + 2)));
    // UEL escape + ENTER + header challenge.
    s += "\x1B%-12345X@PJL\n";
    s += "@PJL ENTER LANGUAGE=CRYPTOPJL\n";
    s += "01";
    hex_append(s, w.challenge_header);
    s += "01\n";
    for (const auto& chunk : w.chunks) {
        hex_append(s, chunk);
        s += '\n';
    }
    s += "\x1B%-12345X\n";
    return {s.begin(), s.end()};
}

}  // namespace crypto
}  // namespace brhll1222
