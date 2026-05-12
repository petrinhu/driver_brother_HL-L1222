# Brother CRYPTOPJL — protocolo decifrado via Ghidra

Decompilação estática de `CryptoUtil.dll` (instalação Brother iPrint&Scan) realizada em 2026-05-12 com Ghidra 12.0.4. Spec byte-exata extraída sem rodar nenhum binário Brother. Implementação própria está em `src/infra/crypto/BrCryptoPjl.{hpp,cpp}` sob licença PolyForm-NC.

> **Aviso**: a `Crypto.dll`/`CryptoUtil.dll` Brother é proprietária. Este documento descreve o protocolo aprendido via RE estática para fins de **interoperabilidade** (DMCA §1201(f)). Binários Brother não entram no repo. Não distribuir derivados das próprias DLLs.

## Wire format: `@PJL ENTER LANGUAGE=CRYPTOPJL`

Brother definiu um PJL language proprietário chamado **CRYPTOPJL** (não documentado publicamente). Layout do stream:

```
\x1B%-12345X@PJL\n                      // UEL escape
@PJL ENTER LANGUAGE=CRYPTOPJL\n         // enter CRYPTOPJL mode
01                                       // marker 1 byte ASCII "01"
[128 bytes em hex (256 chars)]          // header challenge / state buffer
01                                       // marker 1 byte ASCII "01"
\n
[loop chunks até payload acabar]
   %02X repetido (chunk_size + 0x70 bytes em hex)
   \n
\x1B%-12345X\n                          // UEL fechar
```

- **Chunk size máximo**: `0x1070 = 4208 bytes` (constante hard em `cryptopjl_challenge*` decompilados).
- **Overhead por chunk**: `0x70 = 112 bytes` (GCM nonce + tag + AAD wrapped).
- **Cada chunk** = AES-256-GCM ciphertext + auth tag, serializado em hex ASCII.

## Algoritmo cripto

Confirmado via decompilação das funções core:

| Função CryptoUtil | Operação | Notas |
|:---|:---|:---|
| `FUN_10002cc0(ctx)` | **SHA-256 init** | constantes initial `H0..H7 = 0x6a09e667 ... 0x5be0cd19` (FIPS 180-4 §5.3.3); output size `[0x1b] = 0x20` (32 bytes) |
| `FUN_10002d20(ctx, data, len)` | SHA-256 update | block processing 64 bytes |
| `FUN_100029e0(out32, ctx)` | SHA-256 final | padding 0x80 + length suffix |
| `FUN_10002780` | EVP_CipherInit | OpenSSL EVP wrapper |
| `FUN_100027a0` | EVP_CipherUpdate | encrypt/decrypt chunks |
| `FUN_10002680` | EVP_CipherFinal | finalize + tag |
| `FUN_10001d60` | EVP_CIPHER_CTX_ctrl | cmds: `9`=AEAD_SET_IVLEN, `0x10`=GCM_GET_TAG, `0x11`=GCM_SET_TAG |

**Conclusão definitiva**: **AES-256-GCM** com KDF SHA-256.

## KDF (Key Derivation Function)

`FUN_10001000` (encrypt core) chama 3× a sequência `SHA256_init → SHA256_update(password) → SHA256_update(blob_0x80) → SHA256_update(item_slice_0x20) → SHA256_final`. Os 3 outputs são:

| Output (32 B) | Endereço | Uso |
|:---|:---|:---|
| `DAT_100ae1a0` | offset 0xae1a0 | **AES-256 key** (32 bytes) |
| `DAT_100ae180` | offset 0xae180 | **GCM IV/nonce** (truncar para 12 bytes default) |
| `DAT_100ae160` | offset 0xae160 | **AAD** (additional authenticated data) |

Pseudo-código:

```cpp
struct Derived {
    uint8_t key[32];   // AES-256 key
    uint8_t iv[32];    // GCM IV (uses first 12)
    uint8_t aad[32];   // AAD
};

Derived derive(const uint8_t* password, size_t pw_len,
               const uint8_t* blob_0x80,
               const uint8_t* item) {
    Derived d;
    SHA256_CTX c;
    // Key
    SHA256_init(&c);
    SHA256_update(&c, password, pw_len);
    SHA256_update(&c, blob_0x80, 0x80);
    SHA256_update(&c, item + 0x00, 0x20);
    SHA256_final(d.key, &c);
    // IV
    SHA256_init(&c);
    SHA256_update(&c, password, pw_len);
    SHA256_update(&c, blob_0x80, 0x80);
    SHA256_update(&c, item + 0x20, 0x20);
    SHA256_final(d.iv, &c);
    // AAD
    SHA256_init(&c);
    SHA256_update(&c, password, pw_len);
    SHA256_update(&c, blob_0x80, 0x80);
    SHA256_update(&c, item + 0x40, 0x20);
    SHA256_final(d.aad, &c);
    return d;
}
```

## Magic constants ekek1 / ekek3

`decryptopjl_ekek1` usa password **hardcoded** em `DAT_100a8150` (64 bytes na DLL):

```
1e 37 39 9f 2e ca 65 8b e0 c2 24 40 03 93 d6 21
75 d3 ff 30 ff be c8 79 8d 58 21 58 7d 04 8e 01
b7 51 31 31 77 5f 4d 4c 0c 24 74 f7 66 34 4b 8e
c7 47 33 8d ce 67 3b 5e ec ff db a5 0c a4 6a 23
```

`DAT_100a8180` é o mesmo blob deslocado +0x30 (48 bytes adiante) e `DAT_100a81a0` deslocado +0x50, sugerindo que a "password" real são os primeiros ~32-64 bytes desse blob, e os offsets +0x30/+0x50 são argumentos das funções de stretching de buffer (não ekek1 distintas).

Para `cryptopjl_challenge_ekek3`, a password equivalente está em `DAT_100b0400` (zerado em estática; **preenchido runtime** via call de inicialização que ainda não foi rastreada). Pode ser:

1. Mesma password hardcoded `DAT_100a8150` (mais provável).
2. Password derivada da senha do device passada pelo cliente BRAdmin.
3. Combinação password hardcoded + device password (PBKDF2).

`"ekek1"` e `"ekek3"` são apenas **sufixos de função** (não strings no código). Não há literal `"ekek1"` ou `"ekek3"` nos blobs de dados.

## Funções exportadas (call signatures)

```cpp
// Decrypt EDPK lacrado com ekek1 (path leitura inicial).
//   param_1: out buffer (plaintext)
//   param_2: in buffer (ciphertext + header)
//   param_3: in size (total bytes do blob)
int decryptopjl_ekek1(uint8_t* out, const uint8_t* in, int in_size);

// Decrypt PJL genérico (state passado externamente via param_1).
int decryptopjl(StateBuffer* state, uint8_t* out, const uint8_t* in, int in_size);

// Encrypt PJL com challenge "ekek3" (re-encrypt path).
//   param_1: ? (state?)
//   param_2: out buffer para wire PJL formado
//   param_3: in buffer (plaintext)
//   param_4: in size
//   param_5: state buffer (gera state runtime)
int cryptopjl_challenge_ekek3(uint8_t* p1, char* out_pjl,
                              const uint8_t* in, uint in_size,
                              StateBuffer* state);

// MD5 hash (16 B output). Wrapper trivial sobre OpenSSL EVP_md5.
//   param_1: in data
//   param_2: in len
//   param_3: out hash[16]
void hash_md5(const uint8_t* data, uint len, uint8_t* out16);
```

## Reimplementação no projeto (próprio, PolyForm-NC)

Header skeleton em `src/infra/crypto/BrCryptoPjl.hpp` (já criado, com placeholder `NotImplemented`). Próxima fase: substituir skeleton por implementação real usando os achados acima.

```cpp
// src/infra/crypto/BrCryptoPjl.cpp (planejado, Fase 3)
//
// #include <openssl/evp.h>
// #include <openssl/sha.h>
//
// // Hardcoded password EDPK ekek1 (64 bytes, copiada literal da DLL Brother
// // por questão de interop — ver docs/research/cryptopjl_protocol.md).
// // Esses 64 bytes constituem segredo equivalente em qualquer implementação.
// static const uint8_t kEkek1Password[64] = {
//     0x1e, 0x37, 0x39, 0x9f, ...  // ver doc protocolo
// };
//
// Derived BrCryptoPjl::derive_keys(const uint8_t* password, size_t pw_len,
//                                  const uint8_t* blob80,
//                                  const uint8_t* item96) {
//     Derived d;
//     for (int i = 0; i < 3; ++i) {
//         uint8_t* out = (i == 0) ? d.key : (i == 1) ? d.iv : d.aad;
//         EVP_MD_CTX* ctx = EVP_MD_CTX_new();
//         EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);
//         EVP_DigestUpdate(ctx, password, pw_len);
//         EVP_DigestUpdate(ctx, blob80, 0x80);
//         EVP_DigestUpdate(ctx, item96 + i * 0x20, 0x20);
//         uint l = 32; EVP_DigestFinal_ex(ctx, out, &l);
//         EVP_MD_CTX_free(ctx);
//     }
//     return d;
// }
```

## Status

- ✅ Wire format identificado (`@PJL ENTER LANGUAGE=CRYPTOPJL` + chunks hex).
- ✅ Algoritmo confirmado (AES-256-GCM + KDF SHA-256).
- ✅ Password ekek1 hardcoded extraída (64 bytes em `DAT_100a8150`).
- ✅ Chunking parameters confirmados (4208 B chunk + 112 B overhead).
- ⏳ Falta validar com EDPK real gerado por BRAdmin (test vector cliente Windows + roundtrip Linux).
- ⏳ Falta rastrear `DAT_100b0400` (state ekek3 runtime) — provável mesma password ou device-password derivada.

## Risco e ética

- **Backup/restore EDPK** = baixo risco (apenas settings). Implementação direta + roundtrip = OK.
- **Firmware OTA (Recrypt_PJL)** = brick risk se sequência errar. Sem hardware sacrificável + sem NDA Brother, **não implementar**.
- Spec aprendida via RE estático para **interoperabilidade**. Não criar replacement comercial do BRAdmin/iPrint&Scan — uso comercial bloqueado pela própria licença PolyForm-Noncommercial do projeto.

## Próximos passos viáveis sem hardware adicional

1. Implementar `BrCryptoPjl::decrypt_edpk_ekek1` completo usando OpenSSL EVP + password hardcoded extraída.
2. Implementar `BrCryptoPjl::reencrypt_edpk_ekek3` (mesma KDF + AES-GCM, novo nonce randomico).
3. Tests com test vectors estáticos: SHA-256 dos blobs de inicialização match contra valores conhecidos.
4. **Validação**: capturar EDPK gerado em Windows real (Brother iPrint&Scan backup settings) → tentar decrypt em Linux → comparar plaintext layout.