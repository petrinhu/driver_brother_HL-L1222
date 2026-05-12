# Reference assets

## `exemplos/`

Vendored upstream Brother driver materials:
- PPD original
- Cupswrapper original Brother

**Read-only.** Material para reverse engineering trackeado em épico E1. **Nunca apagar sem confirmação.**

## `exemplos/win/`

Driver Windows oficial Brother + DLLs proprietárias (gitignored, ~890 MB total):
- `iPrintScan-Setup-15_1_0_46.exe` (596 MB)
- `Setup_BRAdminPro4_1.22.0000.exe` (36 MB)
- `firmware_novo/Y23E_C1_U-inst-C1.EXE` (218 MB)
- `Brother/` (instalação Windows real do user com 21 subpastas — Crypto.dll, CryptoUtil.dll, ADKCore.dll, BRAdmin.UsbNative.dll, BrMuSNMP.dll, brlm04a.dll, etc).

**APENAS para reverse engineering estático.** Nenhum binário Brother é linkado/carregado/distribuído pelo nosso código.

### Policy RE

Quando conhecimento aprendido via análise estática vira código:
1. Decompile estática (Ghidra/dnfile) → entender algoritmo.
2. Documentar em `docs/research/` (texto, sem bytes Brother).
3. Reimplementar em `src/` sob PolyForm-NC, interface nossa.
4. Validar byte-a-byte via captura USB ou test vector externo.
5. **Zero dependência runtime** de binário Brother.

Artifacts próprios já gerados (PolyForm-NC):

| Aprendido de | Reimplementado em |
|:---|:---|
| `ADKCore.dll` Mode 9 IL | `src/infra/encoders/Mode9Codec.{hpp,cpp}` |
| `ADKCore.dll` wire Brother PCL 1030 | `src/infra/encoders/BrotherBlockEncoder.{hpp,cpp}` |
| `BRAdmin.UsbNative.dll` USB API | `src/infra/usb/BackchannelReader.{hpp,cpp}` |
| `Crypto.dll` + `CryptoUtil.dll` SHA-256 KDF + AES-256-GCM | `src/infra/crypto/BrCryptoPjl.{hpp,cpp}` |
| `BrMuSNMP.dll` | Não convertido (irrelevante HL-L1222 USB-only) |

Detalhes RE em [`docs/research/win_driver_analysis.md`](../../docs/research/win_driver_analysis.md) §"Policy de Reverse Engineering".

## Outros assets

- `expected.bin` — golden binary output para `tests/sandbox/conformity_test.sh`.
- `data/`, `logs/` — runtime artifacts. gitignored where applicable.
- `tests/fixtures/usb/brother_official_print.{pcap,bin}` — captura USB ground-truth do driver Brother oficial. Validation byte-a-byte do BrotherBlockEncoder.

## Ghidra outputs

`docs/research/ghidra/` contém decompiles textuais de 5 DLLs Brother native (CryptoUtil, Crypto, BRAdmin.UsbNative, BrMuSNMP, brlm04a). Inadequado para ADKCore (.NET CIL).
