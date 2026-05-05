# CHANGELOG

Formato baseado em [Keep a Changelog 1.1.0](https://keepachangelog.com/en/1.1.0/).
Versionamento [SemVer 2.0.0](https://semver.org/lang/pt-BR/).

## [Não lançado]

### Added (Adicionado)
- `Mode9Codec` (`src/infra/encoders/Mode9Codec.{hpp,cpp}`): encoder + decoder PCL Compression Mode 9 / Brother BrMode1030. Algoritmo delta-row com seed/source line, flags REPLACE (`0x80`) e INSERT (`0x00`), overflow de offset/count via chunks `0xFF`. Decompilado byte-exato de `ADKCore.dll` (Brother App Dev Kit).
- 11 testes property roundtrip em `tests/unit/test_mode9.cpp`: vazio, idêntico, sólido, alternado, gradiente, overflow offset/count, seed curto, primeira linha sem seed, 200 trials random.
- `StructuredLogger` (`src/infra/logging/`): logger estruturado com timestamp ISO 8601 UTC real, JSON escape correto (quotes, backslash, control chars), rotação por tamanho `.1`..`.N`, mutex thread-safe, filtro por nível Debug/Info/Warn/Error. Substitui `AuditLogger` antigo (timestamp hardcoded, sem rotação).
- 7 testes em `tests/unit/test_logger.cpp` cobrindo routing por nível, ISO 8601, JSON escape, rotação, descarte de antigos, filtro min level.
- Interface `ILogger` (`src/domain/interface/ILogger.hpp`) injetada em `PrintDaemon` via DI.
- `IPrinterEncoder` ganha `begin_stream()` e `end_stream()` para framing PJL header/footer no pipeline streaming.
- `PrintDaemon::run()` emite `begin_stream()` antes do loop e `end_stream()` depois, com `std::cout.flush()` final. Resolve bug onde streaming não emitia framing PJL.
- Container de teste (`Containerfile`): build multi-modo (Release, Sanitize, Fuzz) em Fedora 43 minimal. Espelha ambiente do CI. Default entrypoint roda toda a suíte.
- `scripts/test-print.sh`: smoke print via container com USB device passthrough (`/dev/usb/lp0`).
- `scripts/auto_register.sh` e `scripts/register_runner.sh`: registro automatizado de Forgejo runner.

### Documentation (Documentação)
- `docs/HARDWARE_SPEC.md`: especificações oficiais da Brother HL-L1222 (catálogo + site), comparativo com HL-1222WE, comandos PJL Brother BR* completos, sub-protocolo BRCUSTOMMODE.
- `docs/research/protocol_brother_full.md`: protocolo Brother decifrado, USB Vendor 0x04F9, GUIDs DEVINTERFACE, 60+ comandos PJL, BRCM0001 layout + 13 códigos de erro, PML como wrapper SNMP MIB com OID flags.
- `docs/research/mode9_decompiled.md`: spec byte-exata Mode 9 com pseudocódigo C++ pronto para implementação.
- `docs/research/mibs/BROTHER-MIB.txt`: MIB SNMP Brother oficial (12k linhas, 278 KB, 1000+ OBJECT-TYPEs cobrindo brToner1-4Low, brPrintPages, brJamPlace, brLCDString1-5).
- `docs/research/ghidra/BrMuSNMP_decompile_excerpt.txt`: excerpt de decompilação Ghidra (pipeline validado).
- README.md: hub-and-spoke, links para todos os docs novos.
- CHANGELOG.md: criado.

### CI
- Pipeline Forgejo Actions completo em Fedora 43:
  - Build Release + cppcheck + clang-tidy.
  - 4 binários de teste (`test_encoder`, `test_print_daemon`, `test_logger`, `test_mode9`) sob ASan + UBSan.
  - Coverage via lcov (`build-cov/coverage-lcov/`).
  - Secrets scan via gitleaks (allowlist em `.gitleaks.toml` para falso positivo "what NOT to do" em CONTRACT.md).
  - CVE scan via trivy v0.70.0 com `--skip-dirs runner` para excluir Forgejo Runner vendored.
  - Hardening checksec (PIE/RELRO/canary/NX).
  - Trigger em `push` main, `pull_request` main, `workflow_dispatch`.
- Workflow opt-in `.forgejo/workflows/fuzz.yaml` para libFuzzer 60s (mode UBSan-only para conter RSS em runners pequenos).
- Badge CI dinâmico no README.

### Refactor
- `LogViewerWidget` separado em par `.hpp` / `.cpp` (regra >50 LOC).
- `TelemetryServer::broadcast` marcado `const` (movido `last_client_` para `mutable`).
- `IPrinterEncoder` ganha rule of 5 explícito (delete copy/move).

### Fixed (Corrigido)
- **Crítico**: pipeline streaming do `PrintDaemon::run()` não emitia PJL header (`@PJL JOB NAME=...@PJL ENTER LANGUAGE=PCL`) nem footer (`\x1B%-12345X`), nem fazia flush final do RLE byte-pair. Output binário ficava vazio para qualquer entrada não trivial. Detectado pelo `test_driver_tdd.py` no CI.
- `tests/integration/test_driver_tdd.py` e `tests/sandbox/conformity_test.py`: caminho do binário corrigido para `./build/driver_daemon` (env `DRIVER_DAEMON_BIN` para override). Antes, referenciavam `./driver_daemon`, que só existia como leftover local.
- CI fuzz step: `BrMuSNMP.dll`/`brlm04a.dll` reconhecidos como UI MFC (não encoders), encoder real foi descoberto em `ADKCore.dll`.

### Removed (Removido)
- `GEMINI.md`: arquivo obsoleto apontando para paths inexistentes.
- `AuditLogger` antigo: substituído por `StructuredLogger` (logger estruturado com níveis e rotação).

### Pendências de protocolo (engenharia reversa)
- Adicionados épicos E9 a E20 ao TODO.md (CUPS pipeline, anti-trave, paridade PJL, BRCUSTOMMODE, Mode 9, telemetria firmware, USB discovery, PML opcodes, captura USB, MIB Brother, Crypto.dll, validação Mode9).
- Tabela TODO.md reorganizada topologicamente (cada épico após seus pré-requisitos).

---

## [1.0.0] - 2026-04 (release inicial)

Arquivo `CHANGELOG.md` introduzido nesta sessão; histórico anterior está disponível via `git log` desde o commit raiz.

Marcos consolidados (E1 a E8):
- E1: engenharia reversa do protocolo PJL+RLE.
- E2: camada de domínio (`IPrinterEncoder`, `PrintJob`).
- E3: daemon Unix socket + streaming.
- E3.2: refatoração para `process_chunk()`.
- E4: GUI Qt6 MVVM + tema Breeze embarcado + i18n.
- E5: integração + sandbox de conformidade binária.
- E6: suíte de testes (T1 a T14): unit, integration, fuzz, ASan/UBSan, coverage, gitleaks, trivy, checksec.
- E7: auditorias A1 a A10 com relatório consolidado.
- E8: aplicação dos patches da auditoria (P1, P2, P3).

---

# CHANGELOG (English)

Format based on [Keep a Changelog 1.1.0](https://keepachangelog.com/en/1.1.0/).
Versioning [SemVer 2.0.0](https://semver.org/).

## [Unreleased]

### Added
- `Mode9Codec`: encoder + decoder for PCL Compression Mode 9 / Brother BrMode1030. Delta-row algorithm reverse-engineered byte-exact from `ADKCore.dll` (Brother App Dev Kit). 11 property roundtrip tests.
- `StructuredLogger`: structured logger with real ISO 8601 UTC timestamp, proper JSON escaping, size-based rotation, thread-safe mutex, level filter (Debug/Info/Warn/Error). Replaces legacy `AuditLogger`.
- `ILogger` interface injected into `PrintDaemon` via DI.
- `IPrinterEncoder::begin_stream()` and `end_stream()` for PJL framing in streaming pipeline.
- Test container (`Containerfile`) and `scripts/test-print.sh` for USB smoke print.

### Documentation
- Hardware spec (HL-L1222 vs HL-1222WE), full Brother protocol research, Mode 9 byte-exact spec, official Brother SNMP MIB, Ghidra pipeline excerpt.
- README.md hub linking all new docs.

### CI
- Forgejo Actions pipeline on Fedora 43: build, cppcheck, clang-tidy, ASan+UBSan tests, lcov coverage, gitleaks, trivy CVE scan, checksec.
- Opt-in fuzz workflow.

### Fixed
- **Critical**: streaming pipeline missed PJL header/footer/flush. Output was empty for non-trivial inputs.
- Integration test paths updated to `./build/driver_daemon`.

### Removed
- Stale `GEMINI.md`.
- Legacy `AuditLogger`.
