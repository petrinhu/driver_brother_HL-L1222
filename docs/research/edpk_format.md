# Brother EDPK / Encrypted Device Package — spec

> Spec aprendida via análise estática de `Crypto.dll` + `CryptoUtil.dll` (Brother iPrint&Scan).
> Ver [`win_driver_analysis.md`](win_driver_analysis.md) para inventário. Binários Brother NÃO entram no repo — apenas conhecimento textual.

## Visão geral

EDPK (Encrypted Device Package) é o formato proprietário Brother para backup/restore criptografado de configurações de dispositivo e firmware update. Usado pelo BRAdmin Professional 4 e Brother iPrint&Scan no Windows.

Variantes documentadas no manual oficial (bpr_pro4_h.pdf):

| Extensão | Significado |
|:---|:---|
| `.dpk` | Device Package (não-criptografado, legacy) |
| **`.edpk`** | Encrypted Device Package (com auth) |
| `.eldpk` | Encrypted Light Device Package (subset) |
| `.ssf` | Setting File (variante de alguns modelos) |

## Camadas

```
+---------------------------------------+
| Application: BRAdmin.PF.dll (.NET)    |
| usa P/Invoke [DllImport("Crypto.dll")]|
+---------------------------------------+
| Wrapper: Crypto.dll (i386 native)     |
|  - serializa/deserializa container    |
|  - classes C++ CryptoFileUtil::Auth*  |
+---------------------------------------+
| Cripto: CryptoUtil.dll (i386 native)  |
|  - OpenSSL 1.0.2s static link         |
|  - AES + MD5 + RSA + HMAC             |
+---------------------------------------+
```

## API de alto nível (Crypto.dll exports)

| Função | Assinatura provável | Função |
|:---|:---|:---|
| `New_Crypto_PjlFile` | `Handle New(const wchar_t* path)` | Cria container EDPK vazio |
| `Close_Crypto_PjlFile` | `void Close(Handle h)` | Fecha handle, flush opcional |
| `Check_Crypto_Pjl` | `bool Check(Handle h)` | Valida assinatura/integridade |
| `Check_Model_Code` | `bool CheckModel(Handle h, const char* model)` | Valida que modelo bate |
| `Get_Pjl_Count` | `int Count(Handle h, const wchar_t* challenge)` | N-itens dentro |
| `Get_Recrypt_Pjl_Size` | `size_t Size(Handle h, int idx)` | Tamanho do payload re-encriptado |
| `Recrypt_PJL` | `bool Recrypt(Handle h, int idx, const wchar_t* secret)` | Re-encripta item `idx` com nova senha |

## Classes internas (C++ namespace CryptoFileUtil)

Type info extraído de Crypto.dll via strings (`.?AVAuth*Item@CryptoFileUtil@@`):

```cpp
namespace CryptoFileUtil {
    class AuthItem;                  // base abstract
    class AuthDateItem;              // timestamp + data tlv
    class AuthBinaryItem;            // raw bytes blob
    class AuthStringItem;            // UTF-16 LE string
    class AuthExpireDate;            // expiração do package
    class AuthCustomToolID;          // ID do tool que gerou
    class AuthBrModelCode;           // modelo Brother (ex.: "84UN11")
    class AuthPjlHash;               // MD5/SHA hash do payload PJL
}
```

Container EDPK = sequência de `AuthItem` polimórficos, cada um identificado por type tag + size + payload.

## API de cripto (CryptoUtil.dll exports)

| Função | Função |
|:---|:---|
| `cryptopjl` | Encrypt PJL container genérico |
| `cryptopjl_challenge` | Gera challenge genérico (sem magic) |
| **`cryptopjl_challenge_ekek3`** | Gera challenge com magic `"ekek3"` (path re-encrypt) |
| `decryptopjl` | Decrypt PJL container genérico |
| **`decryptopjl_ekek1`** | Decrypt com magic `"ekek1"` (path leitura inicial) |
| `hash_md5` | MD5 hash de bytes (16 bytes output) |

## Algoritmos disponíveis

`CryptoUtil.dll` linka OpenSSL 1.0.2s estaticamente. Strings confirmam disponibilidade:

| Algoritmo | OpenSSL EVP nome | Uso provável |
|:---|:---|:---|
| **AES-128/192/256** | `EVP_aes_128_cbc`, `EVP_aes_256_cbc`, `EVP_aes_256_gcm` | Encriptação de payload |
| **MD5** | `EVP_md5` | Hash de integridade |
| **SHA-256** | `EVP_sha256` | Hash de assinatura |
| HMAC | `HMAC_CTX` | Auth de message |
| RSA | `EVP_PKEY_RSA` | Assinatura firmware (`md5WithRSAEncryption`) |
| PBE-MD5-DES | `EVP_get_cipherbyname("DES-CBC")` | Legacy (PKCS#5 v1.5 derivação) |
| IDEA / RC2 | — | Strings presentes; pouco provável uso real |

## Protocolo provável (inferido)

```
1. Cliente BRAdmin lê arquivo .edpk do disco.
2. Crypto.dll::New_Crypto_PjlFile(path) carrega header.
3. Crypto.dll chama internamente CryptoUtil.dll::decryptopjl_ekek1(blob, "ekek1"):
   - Deriva chave AES via PBKDF (provável MD5(password || salt || "ekek1")).
   - AES-CBC decrypt do payload.
   - Parse de items AuthItem.
4. Aplicação modifica items.
5. Para gravar: CryptoUtil.dll::cryptopjl_challenge_ekek3(blob, new_secret, "ekek3"):
   - Gera novo challenge.
   - Deriva nova chave AES.
   - Encrypt + assina (MD5 ou RSA).
6. Crypto.dll::Recrypt_PJL escreve container final.
```

## Status de implementação no projeto

| Componente | Status | Localização |
|:---|:---|:---|
| Interface tipada `CryptoFileUtil::Auth*Item` | ⏳ skeleton | `src/infra/crypto/BrCryptoPjl.hpp` (placeholder) |
| Decrypt EDPK | ⏳ TDD red | requer Ghidra de `decryptopjl_ekek1` para spec byte-exata |
| Encrypt EDPK | ⏳ TDD red | requer Ghidra de `cryptopjl_challenge_ekek3` |
| Hash MD5 | ✅ trivial (libcrypto sistema) | será impl direto |
| AES-CBC/GCM | ✅ trivial (libcrypto sistema) | será impl direto |
| KDF para `ekek1`/`ekek3` | ⏳ desconhecido | requer Ghidra |

## Caminho de implementação

1. **Fase 1 (atual)**: header `BrCryptoPjl.hpp` com interface clean + skeleton `.cpp` que ergue `std::runtime_error("not implemented; awaiting Ghidra decompile of decryptopjl_ekek1")`.
2. **Fase 2 (futura)**: Ghidra estático de CryptoUtil.dll → spec byte-exata da KDF + IV layout.
3. **Fase 3**: implementação completa em C++ usando `<openssl/evp.h>` linkando contra `libcrypto` do sistema.
4. **Fase 4**: validação via captura de container EDPK conhecido (gerado em VM Windows) + decrypt + comparação plaintext.

## Riscos / NÃO USAR para firmware OTA

EDPK para backup/restore de settings é low-risk: máximo dano = restaurar config errada. Reversível.

EDPK aplicado a **firmware update** é high-risk: se a sequência de challenge errar, firmware corrompido pode brick o dispositivo. **NUNCA implementar firmware OTA sem hardware sacrificável + suporte do Brother NDA**. Documentado em `TODO.md` E19 como bloqueado-permanente.