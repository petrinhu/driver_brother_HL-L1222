# Reference assets

## `exemplos/` (removida)

Pasta vendored upstream Brother (PPD, cupswrapper, RPM lpd, firmware Windows, DLLs proprietárias) **removida do repo em 2026-05-12**. ~1.6 GB total, totalmente gitignored desde sempre + parte tracked migrada para `cupswrapper/brhll1222.ppd` (PPD final do projeto, não cópia Brother).

Material original ficou apenas no backup local do usuário (não no git). Análise RE preservada em `docs/research/` (textual, sem binários Brother).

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

### Para refazer RE (se necessário)

Material Brother original disponível em:
- iPrint&Scan: https://support.brother.com/
- Firmware HL-L1222: portal Brother (login)
- BRAdmin Pro 4: setup oficial Brother

Re-download local, análise textual, **não comitar binários Brother no repo**.

## Outros assets

- `expected.bin` — golden binary output para `tests/sandbox/conformity_test.sh`.
- `data/`, `logs/` — runtime artifacts. gitignored where applicable.
- `tests/fixtures/usb/brother_official_print.{pcap,bin}` — captura USB ground-truth do driver Brother oficial. Validation byte-a-byte do BrotherBlockEncoder.

## Ghidra outputs

`docs/research/ghidra/` contém decompiles textuais de 5 DLLs Brother native (CryptoUtil, Crypto, BRAdmin.UsbNative, BrMuSNMP, brlm04a). Inadequado para ADKCore (.NET CIL). Textual apenas, sem bytes Brother.
