#include "BrCryptoPjl.hpp"

#include <openssl/evp.h>
#include <openssl/md5.h>

#include <cstring>
#include <stdexcept>

namespace brhll1222 {
namespace crypto {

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

}  // namespace crypto
}  // namespace brhll1222
