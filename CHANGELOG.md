# CHANGELOG

Formato baseado em [Keep a Changelog 1.1.0](https://keepachangelog.com/en/1.1.0/).
Versionamento [SemVer 2.0.0](https://semver.org/lang/pt-BR/).

## [Não lançado]

(nada acumulado desde v1.3.0)

---

## [1.3.0] - 2026-06-02

### Release notes

Release estavel que resolve o problema critico de impressao de paginas densas (textos cheios, tabelas, PDFs densos) na Brother HL-L1222. O firmware da impressora tem apenas 1 MB de RAM; paginas densas a 600 dpi geram um framebuffer de ~4,15 MiB, causando `CODE=30016 MEMORY FULL` e descarte silencioso do job (CUPS reportava "completed" mas nada saia). O driver oficial Windows Brother falha identicamente neste hardware. Esta versao resolve o problema com duas camadas de protecao:

1. **Downscale adaptativo automatico**: quando o footprint comprimido estimado excede ~900 KB, o driver decima o raster 600dpi para 300dpi (kernel OR 2x2, preserva tracos finos) antes de encodar. Resultado: CRM.pdf (pagina A4 densa) = 503 KB (antes 1,23 MB), imprime sem MEMORY FULL, zero acao do usuario. Log no CUPS: `fallback 600->300 dpi (pagina densa, limite de RAM)`.
2. **Deteccao de MEMORY FULL e erro honesto**: `MemoryFullDetector` (parser PJL + varredura cru fail-safe) lida `CODE=30016` via `cupsBackChannelRead()`; o job falha com `ERROR:` claro em vez de silent-discard.

Tambem: fix critico em `BrotherBlockEncoder` (comandos PCL `&u..D`/`*t..R` eram hardcoded em 600; agora condicionam a `config_.resolution`). Total: 174 testes (era 142), 18 binarios, 0 falhas.

### Added
- `src/infra/encoders/RasterDownscale.{hpp,cpp}`: kernel de decimacao 2x2 OR (1bpp MSB-first, trata dimensoes impares).
- `src/infra/encoders/PageDownscaler.{hpp,cpp}`: estimador de footprint por encode-to-memory + decisao 600 vs 300 dpi por job. Limiar configuravel `BR_DOWNSCALE_LIMIT_BYTES` (default ~900 KB). Two-way door: `BR_DOWNSCALE=off` desabilita sem recompilar.
- `src/infra/cups/MemoryFullDetector.{hpp,cpp}`: detector stateful de `CODE=30016` (sticky latch, frame fragmentado seguro).
- `src/infra/usb/LibusbBackchannel.{hpp,cpp}`: back-channel via dlopen libusb-1.0 (zero dep nova de build/RPM). `BackchannelReader` ganha enum `Transport` + fallback opcional; API publica preservada.
- `docs/adr/ADR-001-downscale-adaptativo-memory-full.md`: decisao arquitetural completa do downscale.
- `AGENTS.md`: instrucoes para IA criar wiki Codeberg.
- Wiki Codeberg publicada (10 paginas pt-br, estilo iniciante).

### Fixed
- `BrotherBlockEncoder::begin_stream()`: comandos PCL `&u..D` e `*t..R` eram hardcoded em 600; agora condicionam a `config_.resolution` (300 emite `&u300D`/`*t300R`; 600 byte-exato preservado).
- `UsbFlowController`: `CODE=30016 MEMORY FULL` reclassificado de pause para abort.
- `rastertobrother`: integra PageDownscaler (buffer-then-decide por pagina, resolucao por-job unica) + MemoryFullDetector pos end_stream via `cupsBackChannelRead()`.
- `HARDWARE_SPEC.md` corrigida: premissa "backpressure resolve o 1 MB" era factualmente errada (gargalo e framebuffer, nao FIFO de entrada; pacing nao ajuda na fisica laser).

### Changed
- README.md: badge tests 142 -> 174.

---

## [1.2.1] - 2026-05-13

### Release notes
Patch release: housekeeping de repositório e infraestrutura CI. Remoção de `exemplos/` (~1.6 GB material RE Brother) e `runner/` (~32 MB Forgejo Runner upstream) do repo, com refs históricas anotadas em docs/. Refatoração CLAUDE.md em hub-and-spoke (3 níveis: global/vault/projeto + 19 docs separados). CI Codeberg estabilizado: switch `runs-on: codeberg-small -> docker` para usar runner local registrado (resolve cancelamentos por quota do pool shared). Sem mudanças de funcionalidade no driver.

### Changed
- `.gitignore`: cobertura total `exemplos/` (era `exemplos/win/` apenas) + `runner/`.
- `README.md` PPD path: `cupswrapper/brhll1222.ppd` (era `exemplos/rpm/cupswrapper/...`).
- `scripts/generate-golden.sh`: paths Brother RPM via env vars `BR_RAWTOBR3/BR_RC/BR_FUNC` com fail-fast se ausentes.
- `.forgejo/workflows/{driver,release}.yaml`: `runs-on: docker` (runner local).

### Removed
- `exemplos/` (23 arquivos tracked: brlaser upstream + rpm Brother oficial).
- `runner/` (Forgejo Runner Go vendored, redundante).

### Documentation
- `CLAUDE.md` (global, vault, projeto): refatorados em índice puro + `docs/` separados (hub-and-spoke).
- `~/.claude/memory/`: 3 memórias globais novas (forgejo, forgejo-mcp, woodpecker-ci).
- `docs/research/{win_driver_analysis,mode9_decompiled}.md`, `docs/HARDWARE_SPEC.md`, `docs/claude/reference-assets.md`: refs a `exemplos/` anotadas como históricas.

---

## [1.2.0] - 2026-05-12

### Release notes
Release stable adicionando: HTTP-USB Bridge REST gateway (`brhll1222-bridge` + systemd unit), codec EDPK skeleton (`BrCryptoPjl` com SHA-256 KDF + AES-256-GCM real via OpenSSL libcrypto), CLI `brhll1222-edpk` (inspect/verify), GUI Diagnóstico expandido (FunctionCapability/MaintenanceInfo/ModelInfo/DateTime), PPD MediaWeight (4 buckets g/m²) + 6 MediaType extras, query catalog expansion (7 novos subcomandos `brhll1222-admin`), GUI-LEDS GreenBlink fallback durante print. Reverse engineering via Ghidra de 5 DLLs Brother (CryptoUtil, Crypto, BRAdmin.UsbNative, BrMuSNMP, brlm04a) com docs em `docs/research/`. Backlog reduzido a 1 item ⏳ (VAL.4-EXT papel não-A4). Total 142 tests passing.

### Added
- **HTTP-USB Bridge** (`src/infra/http/HttpToUsbBridge.{hpp,cpp}` + `src/cli/bridge_main.cpp`): REST gateway raw socket POSIX (zero deps externas) com endpoints `GET /health`, `GET /status`, `POST /print`. Binary `brhll1222-bridge` + systemd unit `brhll1222-bridge.service` (opt-in, hardening completo). Validado E2E em hardware: HTTP -> bridge -> lp -> CUPS -> rastertobrother -> USB -> folha física.
- **`BrCryptoPjl` codec EDPK** (`src/infra/crypto/`): KDF SHA-256 (3 derivações) + AES-256-GCM real via OpenSSL libcrypto. Password ekek1 hardcoded (64 bytes extraídos de `DAT_100a8150` em CryptoUtil.dll). Wire format CRYPTOPJL parser/builder (`@PJL ENTER LANGUAGE=CRYPTOPJL` + chunks hex). Decrypt/encrypt completos como skeleton aguardando test vector real (E22 deferred enterprise).
- CLI `brhll1222-edpk` (`src/cli/edpk_main.cpp`): subcomandos `inspect` (JSON dump), `verify` (validate wire), `decrypt`/`encrypt` (skeleton).
- 7 novos subcomandos em `brhll1222-admin`: `capability`, `maintenance`, `modelinfo`, `datetime`, `supplies`, `alerts`, `all`.
- **GUI E23.3 expandido** (`StatusTab`): seções Capacidades (FunctionCapability), Manutenção detalhada (MaintenanceInfo), Metadata (ModelInfo+DateTime).
- **GUI-LEDS.1+.3** (`StatusTab`): logging via qDebug + GreenBlink preservado durante falhas transient (até 3 falhas) durante PRINTING.
- **Sparkline** custom QPainter em `PressureTab` (E10.2.2): mini-gráficos auto-scale para `bytes_in_flight` + `backpressure_retries`, deque 120 pontos.
- **PPD MediaWeight** (`cupswrapper/brhll1222.ppd`): 4 buckets g/m² (G65_75, G75_90, G90_105, G105_163) + 6 MediaType extras (THIN, THICK, THICKER, BOND, ENVELOPE, LABEL). `JobConfig::media_weight` campo novo. `rastertobrother` mapeia bucket para peso médio + auto `paper_feed_speed=HALF` para papel pesado.
- `IPrinterStatus`: 4 métodos novos com default `{}` (`function_capability`, `maintenance_info`, `model_info`, `device_datetime`).
- `BrotherPrinterStatus`: 5 métodos novos implementados + parsing soft-fail.
- 4 structs novas em `PrinterStatus.hpp`: `FunctionCapability`, `MaintenanceInfo`, `ModelInfo`, `DeviceDateTime`.
- 24+ tests novos (BrCryptoPjl wire/AES-GCM/KDF, HTTP bridge, query expansion).

### CLEANUP
- **CLEANUP.1**: `/etc/sudoers.d/printer-test` substituído por `scripts/udev/99-brother-l1222.rules` (MODE 0660 GROUP lp + TAG uaccess) + petrus em group lp.
- **CLEANUP.2**: `scripts/modprobe.d/blacklist-usblp.conf` versionado (libusb-only architecture).

### Documentation
- `docs/research/cryptopjl_protocol.md`: protocolo CRYPTOPJL completo (wire format + algoritmo AES-256-GCM + KDF SHA-256 + magic constants ekek1, ekek3).
- `docs/research/edpk_format.md`: spec EDPK textual.
- `docs/research/win_driver_analysis.md`: inventário completo Brother iPrint&Scan + RE policy.
- `docs/research/snmp_brother.md`: Brother SNMP stack + Phoenix REST framework.
- `docs/research/usb_transport_brother.md`: mapping Brother Win USB para libusb Linux.
- `docs/research/ghidra/`: outputs Ghidra de CryptoUtil, Crypto, BRAdmin.UsbNative, BrMuSNMP, brlm04a (todas native PE32 i386). ADKCore .NET CIL não decompilável via Ghidra (notes documentadas).
- README.md badge bump v1.1.0 para v1.2.0; nova seção troubleshooting BUG-BRAVE.6 (workaround upstream Chromium).

### CI / packaging
- `packaging/brhll1222.spec`: RPM Fedora completo com BuildRequires, Requires, scriptlets systemd/udev/modprobe, %files manifest com binários + units + PPD.

### Fixed
- BUG-BRAVE workaround documentado (Firefox alternativa, PDF para Okular, lp direto). Bug confirmado upstream Brave-stack (não Chromium genérico) por reprodução com driver Brother oficial.

### Removed
- 24 itens cancelados no TODO (E13/E19/E20/E22 cadeias + BUG-BRAVE.1-.4 obsoletas + 16.1.2/18.1.2 sem ROI).

---

## [1.1.0] - 2026-05-12

---

## [1.1.0] - 2026-05-12

### Release notes
Release stable com CUPS integration nativa + Mode9 encoder Brother + libusb-only architecture + telemetria firmware via Bulk IN + UI Qt6 expandida. Todos os 4 bloqueadores release identificados na auditoria A11 foram resolvidos: BUG-BRAVE (confirmado upstream Chromium), CLEANUP.1 (sudoers substituído por udev rule + group lp), CLEANUP.2 (blacklist usblp versionado + libusb-only doc), VAL.4 (A4 smoke validado em hardware; Letter/Legal/A5/B5 movidos para VAL.4-EXT follow-up).

### Added (Adicionado)
- **CUPS integration nativa (E9.1)**: `cupswrapper/brhll1222.ppd` PPD independente da árvore Brother oficial; `src/infra/cups/rastertobrother.cpp` filter C++20 (PWG raster → BrotherBlockEncoder → PJL+PCL+Mode9); `scripts/install.sh` estendido com detecção URI USB e criação de fila CUPS `brhll1222`. Smoke-testado: `gs -sDEVICE=pwgraster | rastertobrother` produz 10.5 KB válidos a partir de 22 KB PWG raster.
- **`BrotherBlockEncoder` é o único encoder suportado**. `Mode9PclEncoder` (PCL5 standard) e `BrotherL1222Encoder` (legacy RLE) removidos: ambos descartados silenciosamente pelo firmware L1222 entry-level, que aceita exclusivamente o formato proprietário Brother PCL Mode 1030. Confirmado byte-a-byte via captura USB do driver oficial e re-validado empiricamente em 2026-05-06 (89 KB output PCL standard enviado + PAGECOUNT inalterado). Encoder funcional validado em hardware físico Brother HL-L1222 plugado, 600 dpi A4. Imprime Lorem Ipsum perfeito (foto-validado 2026-05-06). Emite formato proprietário Brother decifrado: PJL header completo + PCL setup byte-exato (`\x1B"E"\x1B&l26a6d1E\x1B&l1001H\x1B&u600D\x1B*t600R\x1B&l1X\x1B&l0S\x1B*b1030m`) + bands de 128 linhas em layout `<N>w\x00<L><concat lines Mode9>` + footer `1030M\x0C` + `@PJL EOJ` + UEL. Confirmação cronológica: vertical bars (REPLACE bug) → text com artefatos (seed reset bug) → output perfeito (sem reset). Mantém seed contínuo entre bands.
- 6 tests em `tests/unit/test_brother_block_encoder.cpp` (PJL header, PCL setup, block emission per band, blank band shortcut, block header `<N>w\x00<L>` format, ground-truth framing match).
- Capture USB ground-truth `tests/fixtures/usb/brother_official_print.{pcap,bin}` + README.md com decodificação byte-a-byte do protocolo Brother proprietário (validado byte-exato vs nosso encoder).
- Scripts hardware: `scripts/usb-prepare.sh` (modprobe usblp + perms), `scripts/usb-capture.sh` + `build/usb-decode` (pcap usbmon → bin via C++), `scripts/test-physical-print.sh`, `scripts/test-minimal-print.sh`, `scripts/generate-golden.sh`. Backchannel queries via `brhll1222-admin status`.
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
- **Crítico (Mode9 REPLACE byte-incorreto)**: encoder antigo emitia comandos REPLACE com cnt bytes literais (todos diferentes). Brother spec define REPLACE (control bit 7=1) como "1 byte de valor repetido cnt vezes"; INSERT (bit 7=0) é literal cnt bytes. Encoder e decoder estavam internamente consistentes (roundtrip passava) mas divergiam do firmware. Sintoma: barras verticais repetidas no Y na impressora. Fix: REPLACE só para runs de mesmo byte; INSERT para literais.
- **Crítico (seed reset entre bands)**: implementação inicial zerava o seed no início de cada band. Empiricamente printer L1222 mantém seed contínuo ao longo do job; resetar gerava artefatos visuais (pontos abaixo do baseline) na primeira linha de cada band a cada 128 linhas raster. Fix: seed = linha anterior sempre.
- **Crítico**: pipeline streaming do `PrintDaemon::run()` não emitia PJL header (`@PJL JOB NAME=...@PJL ENTER LANGUAGE=PCL`) nem footer (`\x1B%-12345X`), nem fazia flush final do RLE byte-pair. Output binário ficava vazio para qualquer entrada não trivial. Detectado pelo integration test no CI.
- `tests/integration/test_driver_tdd.sh` e `tests/sandbox/conformity_test.sh`: caminho do binário corrigido para `./build/driver_daemon` (env `DRIVER_DAEMON_BIN` para override). Antes, referenciavam `./driver_daemon`, que só existia como leftover local.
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

(nothing accumulated since v1.1.0)

---

## [1.1.0] - 2026-05-12

### Release notes
Stable release with native CUPS integration, Brother Mode9 encoder, libusb-only USB architecture, firmware telemetry via Bulk IN, and expanded Qt6 GUI. All four release blockers identified in audit A11 are resolved: BUG-BRAVE (confirmed upstream Chromium), CLEANUP.1 (sudoers replaced by udev rule + group lp), CLEANUP.2 (usblp blacklist versioned with libusb-only documentation), VAL.4 (A4 smoke validated on hardware; Letter/Legal/A5/B5 moved to VAL.4-EXT follow-up).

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
