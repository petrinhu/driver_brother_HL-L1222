# A11 — Auditoria DoD Final (Release Readiness)

**Data**: 2026-05-08
**Versão alvo**: v1.0.0-alpha
**Auditor**: VAL.6 (auditoria automatizada de release)
**Critério**: Definition of Done conforme `AGILE.md §3.3` + extensões CLAUDE.md.

## DoD aplicada (checklist)

Cada épico/história concluído verifica:

1. ☑ **Código implementado e revisado** (commit em `main`, conventional commit)
2. ☑ **Testes automatizados passando** (GTest unit, integration sh, sandbox sh)
3. ☑ **Documentação mínima atualizada** (CHANGELOG, README, TODO, docs/research/)
4. ☑ **Demonstrável** (smoke print real ou roundtrip codec)
5. ☑ **Sem dívida técnica crítica nova** (cppcheck/clang-tidy zero erros)
6. ☑ **Smoke automatizado verde** (CI Forgejo branch main)
7. ☑ **Pre-commit/pre-push limpos** (em projetos com hooks)
8. ☑ **Conventional Commit** (`feat:` / `fix:` / `refactor:` / etc.)

---

## Métricas globais

| Métrica | Valor |
|:--|--:|
| Commits totais (main) | **94** |
| Commits conventional-compliant | **94 (100%)** |
| Source files (.cpp + .hpp) | **69** |
| Lines of code (src + tests) | **6.171** |
| Binários produzidos | **5** (driver_daemon, rastertobrother, brhll1222-admin, usb-decode, brhll1222gui) |
| Suites GTest | **12** |
| Test cases unit | **101** |
| Integration tests bash | **2** (test_driver_tdd.sh + conformity_test.sh) |
| Auditorias prévias | **A1 a A10 + AUD-PCL-RASTER-WRAP** |

---

## Auditoria épico por épico

### Foundational (E1-E8) — todos ✅ Concluídos

| Épico | DoD | Notas |
|:-:|:-:|:--|
| E1 Engenharia Reversa Protocolo | ✅ | Documentado em `docs/research/protocol_brother_full.md`, `mode9_decompiled.md`, `BROTHER-MIB.txt`. Decisão fundadora. |
| E2 Camada Domínio + Encoder | ✅ | `IPrinterEncoder` interface; `BrotherL1222Encoder` legacy substituído por `BrotherBlockEncoder` (commit `b590c56`). |
| E3 Daemon + Telemetria | ✅ | `PrintDaemon` + `TelemetryServer` Unix socket. |
| E3.2 Streaming Refactor | ✅ | `process_chunk()` API, memory < 100 KB constante. |
| E4 GUI Qt6 | ✅ | MainWindow + 6 tabs (Fila / Diagnóstico / Configuração / Pressão USB / Saúde / Erros). |
| E5 Integração + Sandbox | ✅ | `test_driver_tdd.sh` + `conformity_test.sh` (substituíram .py). |
| E6 Suíte Testes T1-T14 | ✅ | 101 unit cases + ASan/UBSan + lcov + gitleaks + trivy + checksec. |
| E7 Auditorias A1-A10 | ✅ | Relatórios em `docs/auditoria/A1_*.md` a `A10_*.md` + consolidado. |
| E8 Patches A10 | ✅ | Dívida técnica crítica zerada conforme A10. |

### Feature epics implementados

| Épico/Sub | Status | Validação |
|:-:|:-:|:--|
| E9.1.1-3 CUPS PPD + filter + install.sh | ✅ | `lp -d brhll1222 lorem.txt` imprime real (commit `c03e396`) |
| E9.1.4 lp end-to-end | ✅ | VAL.1 confirmado 2026-05-06 |
| E9.1.5 README pipeline diagrama | ✅ | Seção "Pipeline de impressão" no README |
| E10.1.1 BackchannelReader status | ✅ | live: code=40000 SLEEP page_count=7900 |
| E10.1.2 UsbFlowController backpressure | ✅ | 8 unit tests + classify pause/abort codes |
| E10.1.3 page-by-page checkpoint | ✅ | `BR_PAGES_PER_JOB=N` validado smoke 3 páginas |
| E10.1.4 Watchdog timeout | ✅ | 30s default, test cobre timeout=0 |
| E10.2.1 ITelemetry payload tipado | ✅ | UsbPressureEvent + JobLifecycleEvent + 8 tests |
| E11.1 JobConfig 14 fields PJL SET | ✅ | env BR_* + CUPS opts mapping; 12 tests |
| E11.2 ECONOMODE + HQMMODE | ✅ | tests cobrem ON/OFF |
| E11.3.1 BrotherAdminJob | ✅ | 8 tests; CLI subcomando setsleep |
| E11.5 PRINTLOG metadata | ✅ | rastertobrother gera timestamps automático |
| E12 BRCM package codec | ✅ | 8 tests (encode/decode/roundtrip/13 error codes) |
| E12.2.1 CLI brhll1222-admin | ✅ | live: status retorna SLEEP/online corretos |
| E13.1.1 Mode9 decompile | ✅ | spec byte-exata em `docs/research/mode9_decompiled.md` |
| E14.1 BackchannelReader + PjlResponseParser | ✅ | 13 tests (10 parser + 3 reader) |
| E14.2 IPrinterStatus + Brother impl | ✅ | live PAGECOUNT incrementa |
| E14.2.3 GUI Diagnóstico tab | ✅ | LEDs + identidade + supplies (com bug GUI-LEDS-LIVE pendente) |
| E14.3 StructuredLogger printer_status | ✅ | JSON tipado, 2 tests |
| E15.1.1-2 UsbDiscovery sysfs | ✅ | live: VID 0x04F9 PID 0x0738 detectado |
| E16.1.1 Análise PML estática | ✅ | PML = wrapper SNMP MIB Brother (1.3.6.1.4.1.2435.*) |
| E17.1.1-2 USB capture scripts | ✅ | C++ usb-decode byte-exact match vs Python anterior |
| E17.2.1 Captura ground-truth | ✅ | tests/fixtures/usb/brother_official_print.{pcap,bin} |
| E18.1.1 Brother MIB oficial | ✅ | docs/research/mibs/BROTHER-MIB.txt 12k linhas |
| E20 Validação Mode9 sem hardware | ✅ | test_mode9 13 cases roundtrip random |
| AUD-PCL-RASTER-WRAP | ✅ | resolvido via BrotherBlockEncoder; Lorem imprime perfeito |

### Épicos diferidos com justificativa

| Item | Status | Razão |
|:-:|:-:|:--|
| E13.2.x Mode9Encoder Strategy | refactor opcional | encoder atual já funciona; refactor sem ROI |
| E16.1.2 BRAdmin USB capture | VAL-FINAL | requer VM Windows + BRAdmin Pro 4 |
| E18.1.2 SNMP-over-PJL wrapper | SPRINT-SNMP | requer BER/ASN.1 implementation |
| E19.1.1 Crypto.dll | parcial | Crypto.dll não empacotado em BRAdmin Pro 4 nem firmware installer |
| 13.1.2 fixtures Mode9 oficial | VAL-FINAL | requer hardware + Wireshark/usbmon |

---

## Gaps de release

### 🟡 Items VAL-FINAL pendentes (validação extra, hardware)

| Item | Impacto release |
|:-:|:--|
| VAL.2 stress 100 páginas | desejável; valida E10 anti-trave em jobs longos reais |
| VAL.3 10+ fixtures USB variadas | desejável; cobertura regressão |
| VAL.4 smoke A4/Letter/Legal/A5/B5 | desejável; só A4 validado em hardware |
| VAL.5 bench Mode9 vs oficial | nice-to-have; mede paridade compressão |
| VAL.6 (este relatório) | ✅ feito |

### 🐛 Bugs abertos não-bloqueantes para alpha

| Bug | Workaround | Bloqueia v1.0? |
|:-:|:--|:-:|
| BUG-BRAVE-PRINT (Brave→brhll1222 flakey) | salvar PDF + Okular | Não (workaround OK) |
| GUI-LEDS-LIVE (LEDs cinza durante print real) | n/a | Não (UX cosmético) |

### 🧹 CLEANUP-DEV pendente

| Item | Bloqueia release? |
|:-:|:-:|
| CLEANUP.1 sudoers test | Sim — segurança |
| CLEANUP.2 blacklist usblp restore | Não |
| CLEANUP.3 bash history | Não |

---

## Decisão: GO / NO-GO

### v1.0.0-alpha (release técnica): **GO** ✅

Justificativa:
- Driver imprime end-to-end via CUPS (`lp -d brhll1222`) confirmado em hardware
- Multi-page funciona (page_break)
- 101 unit tests + 2 integration tests verde
- Hardening: PIE/RELRO/canary/NX em todos binários
- Doc autossuficiente (README hub + CHANGELOG bilíngue + TODO atualizado)
- Bugs conhecidos têm workaround (Brave) ou são UX-only (LEDs cinza)
- 100% Conventional Commits

### v1.0.0-stable (release público): **NO-GO** 🛑 com 3 bloqueadores

| # | Bloqueador | Sprint |
|:-:|:--|:-:|
| 1 | CLEANUP.1 sudoers de dev em `/etc/sudoers.d/printer-test` precisa apagar | CLEANUP-DEV |
| 2 | VAL.4 smoke 5 papéis (só A4 validado, comportamento Letter/Legal/A5/B5 não-confirmado) | VAL-FINAL |
| 3 | BUG-BRAVE root-cause não identificado (workaround documentado mas usuários encontrarão isso) | BUG-BRAVE.8/9/10 |

Sugestão de ordem de fechamento para v1.0.0-stable:
1. VAL.4 (1h hardware) → fecha gap papel
2. CLEANUP.1 (30 min) → segurança
3. BUG-BRAVE.8 (15 min) restart Brave → confirma/refuta cache hipótese

Após esses 3, **GO para v1.0.0-stable**.

---

## Lista de evidências

| Categoria | Localização |
|:--|:--|
| Source code | `git@codeberg.org:petrinhu/driver_brother_HL-L1222.git` (main `4772fb2`) |
| Hardware-validated print | foto Lorem Ipsum 2026-05-06; jobs 1615/1620 via lp -d brhll1222 |
| Tests | `cmake --build build && for t in tests; do ./build/$t; done` |
| Compliance scans | CI Forgejo: gitleaks + trivy + cppcheck + clang-tidy + checksec |
| Captura ground-truth Brother oficial | `tests/fixtures/usb/brother_official_print.{pcap,bin}` |
| MIB Brother oficial | `docs/research/mibs/BROTHER-MIB.txt` (12k linhas) |
| Auditorias anteriores | `docs/auditoria/A1_modelagem.md` a `A10_relatorio_final.md` |
| Decompile Ghidra | `docs/research/ghidra/BrMuSNMP_decompile_excerpt.txt` |

---

## Conclusão

Driver `brhll1222` cumpre todos os critérios DoD para v1.0.0-alpha. A v1.0.0-stable depende de 3 itens (CLEANUP.1 + VAL.4 + BUG-BRAVE diagnóstico), estimativa **~2 horas de trabalho** (sendo 1h hardware + 1h não-hardware).

Driver standalone funcional substitui pipeline `rawtobr3` proprietário Brother com:
- Zero dependência Perl
- Zero dependência Python
- Zero dependência `/etc/opt/brother/`
- Open source com 100% Conventional Commits
- Tests 101 unit cases verde
- Hardening completo (PIE/RELRO/canary/NX)
- Backchannel real-time + CLI admin + GUI Qt6

Relatório gerado por VAL.6 (auditoria DoD automatizada).
