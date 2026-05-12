#ifndef BR_CRYPTO_PJL_HPP
#define BR_CRYPTO_PJL_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// Interface tipada para o formato Brother EDPK (Encrypted Device Package).
// Spec aprendida via análise estática de Crypto.dll + CryptoUtil.dll
// (Brother iPrint&Scan); ver docs/research/edpk_format.md.
//
// IMPORTANTE: este arquivo é arquitetura nossa, reimplementação em C++20
// sob licença PolyForm-Noncommercial. NÃO linka contra binários Brother.
// Implementação completa requer Ghidra de CryptoUtil.dll para spec
// byte-exata da KDF + IV layout (E19 bloqueado-permanente). Skeleton
// atual permite ler/escrever header + container TLV; cripto subjacente
// usa OpenSSL EVP_aes_* via libcrypto do sistema.
namespace brhll1222 {
namespace crypto {

// Variantes de item polimórfico (mapeia classes CryptoFileUtil::Auth*).
enum class AuthItemType : std::uint8_t {
    Unknown = 0,
    DateItem = 1,
    BinaryItem = 2,
    StringItem = 3,
    ExpireDate = 4,
    CustomToolID = 5,
    BrModelCode = 6,
    PjlHash = 7,
};

// Wrapper polimórfico para cada Auth*Item dentro do container EDPK.
struct AuthItem {
    AuthItemType type = AuthItemType::Unknown;
    std::variant<std::monostate,
                 std::string,                       // String/CustomToolID/BrModelCode
                 std::vector<std::uint8_t>,         // Binary/PjlHash
                 std::uint64_t>                     // Date/ExpireDate (epoch seconds)
        payload;
};

// Container EDPK decodificado.
struct EdpkContainer {
    std::string model_code;                          // AuthBrModelCode
    std::optional<std::uint64_t> expire_date;        // AuthExpireDate (epoch)
    std::optional<std::string> custom_tool_id;       // AuthCustomToolID
    std::vector<AuthItem> items;                      // demais itens
    std::vector<std::uint8_t> pjl_hash;               // AuthPjlHash (16 bytes MD5 ou 32 SHA256)
};

// Erros típicos do codec.
enum class CryptoError {
    Ok = 0,
    BadFormat,           // header inválido
    BadHash,             // pjl_hash não bate
    BadModel,            // model code não bate
    NotImplemented,      // operação aguarda spec byte-exata (decompile)
    OpenSslError,        // libcrypto retornou falha
    Expired,             // ExpireDate passou
};

// Codec EDPK. Métodos retornam CryptoError::NotImplemented quando spec
// byte-exata ainda não foi extraída via Ghidra de CryptoUtil.dll
// (decryptopjl_ekek1 + cryptopjl_challenge_ekek3 + KDF + IV layout).
class BrCryptoPjl {
public:
    BrCryptoPjl();
    ~BrCryptoPjl();

    BrCryptoPjl(const BrCryptoPjl&) = delete;
    BrCryptoPjl& operator=(const BrCryptoPjl&) = delete;
    BrCryptoPjl(BrCryptoPjl&&) = delete;
    BrCryptoPjl& operator=(BrCryptoPjl&&) = delete;

    // Encripta MD5 hash de bytes arbitrários (16 bytes output). Equivalente
    // a CryptoUtil.dll::hash_md5. Implementado direto via libcrypto;
    // trivial, sem dependência de spec proprietária.
    [[nodiscard]] static std::vector<std::uint8_t> md5(
        const std::vector<std::uint8_t>& data);

    // AES-256-CBC encrypt/decrypt diretos via libcrypto (sem KDF Brother).
    // Útil para testes de unidade e para a Fase 3 quando KDF Brother
    // estiver decifrada.
    [[nodiscard]] static std::vector<std::uint8_t> aes_cbc_encrypt(
        const std::vector<std::uint8_t>& plaintext,
        const std::vector<std::uint8_t>& key32,
        const std::vector<std::uint8_t>& iv16);

    [[nodiscard]] static std::vector<std::uint8_t> aes_cbc_decrypt(
        const std::vector<std::uint8_t>& ciphertext,
        const std::vector<std::uint8_t>& key32,
        const std::vector<std::uint8_t>& iv16);

    // SHA-256 hash (32 bytes output). Spec aprendida via decompile de
    // CryptoUtil.dll::FUN_10002cc0/d20/29e0 (constantes initial state
    // FIPS 180-4 §5.3.3 confirmadas). Implementação via OpenSSL EVP.
    [[nodiscard]] static std::vector<std::uint8_t> sha256(
        const std::vector<std::uint8_t>& data);

    // Material derivado para AES-256-GCM CRYPTOPJL.
    struct DerivedKeys {
        std::vector<std::uint8_t> key;   // 32 bytes AES-256
        std::vector<std::uint8_t> iv;    // 12 bytes GCM nonce (truncado de 32)
        std::vector<std::uint8_t> aad;   // 32 bytes additional authenticated data
    };

    // KDF Brother CRYPTOPJL: 3× SHA-256(password ‖ blob ‖ item_slice) →
    // key, IV, AAD. Spec aprendida via Ghidra de CryptoUtil.dll::FUN_10001000
    // (encrypt core) e FUN_10001240 (decrypt core).
    //
    // - password: ~64 bytes (hardcoded em CryptoUtil.dll para ekek1; device-
    //   password derivada para ekek3 — runtime).
    // - blob: 128 bytes (state buffer EDPK).
    // - item: 96 bytes (3× 32-byte slices, cada uma alimenta um SHA-256).
    [[nodiscard]] static DerivedKeys derive_keys(
        const std::vector<std::uint8_t>& password,
        const std::vector<std::uint8_t>& blob_128,
        const std::vector<std::uint8_t>& item_96);

    // AES-256-GCM encrypt/decrypt via OpenSSL EVP. GCM tag 16 bytes,
    // appended ao ciphertext quando do_encrypt=true. Retorna vector vazio
    // em caso de falha de auth (tag mismatch) ou input inválido.
    [[nodiscard]] static std::vector<std::uint8_t> aes_gcm_encrypt(
        const std::vector<std::uint8_t>& plaintext,
        const std::vector<std::uint8_t>& key32,
        const std::vector<std::uint8_t>& iv12,
        const std::vector<std::uint8_t>& aad);

    [[nodiscard]] static std::vector<std::uint8_t> aes_gcm_decrypt(
        const std::vector<std::uint8_t>& ciphertext_with_tag,
        const std::vector<std::uint8_t>& key32,
        const std::vector<std::uint8_t>& iv12,
        const std::vector<std::uint8_t>& aad);

    // Acesso à password ekek1 hardcoded em CryptoUtil.dll Brother (64 bytes
    // extraídos via Ghidra de DAT_100a8150). Considerada segredo equivalente
    // — qualquer implementação que decripte EDPK ekek1 precisa expor esses
    // mesmos bytes. Detalhes em docs/research/cryptopjl_protocol.md.
    [[nodiscard]] static std::vector<std::uint8_t> ekek1_password();

    // Wire format CRYPTOPJL Brother (vide docs/research/cryptopjl_protocol.md).
    struct CryptopjlWire {
        std::vector<std::uint8_t> challenge_header;  // 128 bytes header
        std::vector<std::vector<std::uint8_t>> chunks;
    };

    // Parse stream `@PJL ENTER LANGUAGE=CRYPTOPJL` em estrutura tipada.
    // Aceita PJL prefix completo (UEL+ENTER) ou inner-only.
    [[nodiscard]] static CryptopjlWire parse_cryptopjl_wire(
        const std::vector<std::uint8_t>& wire);

    // Constrói stream CRYPTOPJL byte-exato a partir de header + chunks.
    [[nodiscard]] static std::vector<std::uint8_t> build_cryptopjl_wire(
        const CryptopjlWire& w);

    // Constantes do wire format (vide docs/research/cryptopjl_protocol.md).
    static constexpr std::size_t kChallengeHeaderBytes = 128;
    static constexpr std::size_t kChunkMaxBytes = 0x1070;
    static constexpr std::size_t kChunkOverheadBytes = 0x70;

    // Decrypt de container EDPK serializado (`.edpk`) com magic Brother
    // `ekek1`. Equivalente a CryptoUtil.dll::decryptopjl_ekek1.
    //
    // STATUS: skeleton. Retorna CryptoError::NotImplemented enquanto KDF
    // exata + layout do header EDPK não estiverem decifrados via Ghidra.
    [[nodiscard]] CryptoError decrypt_edpk_ekek1(
        const std::vector<std::uint8_t>& blob,
        const std::string& password,
        EdpkContainer& out);

    // Re-encrypt de container EDPK com magic Brother `ekek3`. Equivalente
    // a CryptoUtil.dll::cryptopjl_challenge_ekek3.
    //
    // STATUS: skeleton. Mesma observação acima.
    [[nodiscard]] CryptoError reencrypt_edpk_ekek3(
        const EdpkContainer& in,
        const std::string& new_password,
        std::vector<std::uint8_t>& out);

    // Valida que o `model_code` do container bate com o modelo passado.
    // Equivalente a Crypto.dll::Check_Model_Code.
    [[nodiscard]] static bool check_model_code(
        const EdpkContainer& c, const std::string& model);

    // Verifica integridade via AuthPjlHash (MD5 do payload pjl). Equivalente
    // a Crypto.dll::Check_Crypto_Pjl.
    [[nodiscard]] bool check_integrity(const EdpkContainer& c);
};

}  // namespace crypto
}  // namespace brhll1222

#endif  // BR_CRYPTO_PJL_HPP
