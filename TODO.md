# TODO.md

## TEMA: Driver Nativo Brother HL-L1222 (C++20 / Qt6)

> Tabela ordenada topologicamente: cada épico aparece após seus pré-requisitos.
> Dentro de cada épico, tarefas em ordem de dependência interna.
>
> **Cadeias de trabalho pendente:**
> 1. **BUG-MEM (ATIVO, crítico): página densa estoura RAM 1 MB — Onda 1 (diagnóstico) → 2 (decisão arq.) → 3 (backpressure) → 4 (mitigações) → 5 (validação).** Vide incidente CRM.pdf 2026-06-02.
> 2. Encoder avançado: E11 → E13 → E20 (cancelado)
> 3. Admin / settings: E11 → E12 → E16 → E18
> 4. CUPS end-to-end: E9 → E10 → E14
> 5. Captura/Discovery USB: E15, E17 (independentes)
> 6. Firmware update: E19 (independente, futuro distante)

| ID | Grupo | Descrição Técnica | Prioridade | Pré-requisito | Dificuldade | Status | Estado Auditado |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **E1** | **ÉPICO** | **Engenharia Reversa e Pesquisa de Protocolo** | Crítica | - | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 1.1 | História | Como dev, quero capturar dumps binários (Print-to-File) para ter fonte de verdade. | Alta | - | Fácil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 1.1.1 | Tarefa | Executar análise bit-a-bit dos comandos PJL e RLE no driver original. | Crítica | 1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E2** | **ÉPICO** | **Camada de Domínio e Processamento Raster** | Alta | E1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.1 | História | Como sistema, quero uma abstração de encoder (DIP) para isolar lógica de hardware. | Alta | E1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.1.1 | Tarefa | Definir `IPrinterEncoder` e entidades `PrintJob` (SOLID/CONTRACT.md). | Alta | 2.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.1.2 | Tarefa | Implementar `BrotherL1222Encoder` com compressão RLE. | Crítica | 2.1.1, 1.1.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.2 | História | Como QA, quero testes unitários (T1) para garantir integridade do encoder. | Alta | 2.1.2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.2.1 | Tarefa | Criar suíte GTest para `BrotherL1222Encoder` vs Mock Data. | Alta | 2.2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E3** | **ÉPICO** | **Camada de Aplicação (Telemetria & Daemon)** | Alta | E2 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.1 | História | Como usuário, quero telemetria real-time (Sockets) sem travar a impressão. | Alta | E2 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.1.1 | Tarefa | Implementar `brhll1222d` (Unix Socket Server + Polling USB/PJL). | Alta | 3.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.1.3 | Tarefa | Implementar persistência auditável em `errors.json` e `saude.json`. | Alta | 3.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E3.2** | **Tarefa** | **Refatoração para Processamento via Streams (Escalabilidade)** | Crítica | E3 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.2.1 | Tarefa | Refatorar `IPrinterEncoder` para suporte a `process_chunk()`. | Crítica | E3.2 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.2.2 | Tarefa | Migrar Daemon para loop de leitura/escrita em buffers pequenos. | Crítica | 3.2.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E4** | **ÉPICO** | **Camada de Apresentação (GUI Qt6)** | Média | E3 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 4.1 | História | Como usuário, quero uma interface MVVM para gerenciar fila e auditoria. | Média | E3 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 4.1.1 | Tarefa | Setup Qt6 MainWindow e Conector de Telemetria (Live Events). | Alta | 3.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 4.1.2 | Tarefa | Implementar visualizador amigável de Auditoria (Parse JSON). | Média | 3.1.3 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 4.1.3 | Tarefa | Implementar Fila de Impressão (MVVM). | Média | 4.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E5** | **ÉPICO** | **Integração e Qualidade Final** | Crítica | E1, E2, E3 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.1 | História | Como engenheiro, quero um Sandbox (T14) para garantir conformidade binária. | Crítica | 2.2.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.1.1 | Tarefa | Implementar script de comparação binária (Filtro vs Dump Original). | Crítica | 5.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.2 | História | Como usuário, quero um instalador automatizado com systemd units. | Alta | 5.1.1, 4.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.2.1 | Tarefa | Criar script de deploy e empacotamento. | Alta | 5.2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E6** | **ÉPICO** | **Suíte de Testes Completa (TESTES.md T1-T14)** | Crítica | E5 | Difícil | ✅ Concluído | — |
| | | | | | | | |
| 6.1 | História | Como dev, quero cobertura unitária ≥70% nos módulos críticos (T1). | Alta | 2.2.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 6.1.1 | Tarefa | Expandir GTest para `PrintDaemon`, `CupsGateway`, `TelemetryServer`. | Alta | 6.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 6.1.2 | Tarefa | Integrar `lcov`/`gcovr` no CMake e gerar relatório HTML em `build/coverage/`. | Alta | 6.1.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 6.2 | História | Como dev, quero análise estática limpa (T2) — `cppcheck` + `clang-tidy`. | Alta | E5 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 6.2.1 | Tarefa | Adicionar target `make lint` (cppcheck + clang-tidy) e rodar no CI. | Alta | 6.2 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 6.3 | História | Como dev, quero build instrumentado com ASan/UBSan (T4) para detectar UB e leaks. | Alta | E5 | Média | ✅ Concluído | — |
| | | | | | | | |
| 6.3.1 | Tarefa | Adicionar `-DCMAKE_BUILD_TYPE=Sanitize` com `-fsanitize=address,undefined`. | Alta | 6.3 | Média | ✅ Concluído | — |
| | | | | | | | |
| 6.3.2 | Tarefa | Rodar test_encoder + integration tests sob ASan no CI. | Alta | 6.3.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 6.4 | História | Como dev, quero fuzzing do encoder RLE (T3) contra inputs malformados. | Média | 6.1.1 | Difícil | ✅ Concluído | — |
| | | | | | | | |
| 6.4.1 | Tarefa | Setup libFuzzer harness em `tests/fuzz/encoder_fuzz.cpp`. | Média | 6.4 | Difícil | ✅ Concluído | — |
| | | | | | | | |
| 6.5 | História | Como dev, quero scanning de secrets (T8) e CVEs em deps (T12). | Crítica | E5 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 6.5.1 | Tarefa | Adicionar `gitleaks` + `trufflehog` ao pipeline CI. | Crítica | 6.5 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 6.5.2 | Tarefa | Adicionar `trivy fs .` ao pipeline CI (CVE scanner). | Alta | 6.5 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 6.6 | História | Como dev, quero scanning de binário (T7) — `checksec` + `strings`. | Média | 5.2.1 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 6.6.1 | Tarefa | Validar `driver_daemon` com PIE/RELRO/canary/NX habilitados. | Média | 6.6 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| **E7** | **ÉPICO** | **Auditoria Completa (AUDITORIAS.md A1-A10)** | Crítica | E6 | Difícil | ✅ Concluído | — |
| | | | | | | | |
| 7.1 | História | Como auditor, quero relatório de descoberta e modelagem (A1) do projeto. | Alta | E6 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.1.1 | Tarefa | Gerar diagrama de componentes (camadas + dependências) e salvar em `docs/auditoria/A1_modelagem.md`. | Alta | 7.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.2 | História | Como auditor, quero validação de arquitetura (A2) — zero violações de camada. | Crítica | 7.1.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.2.1 | Tarefa | Auditar dependências cruzadas (Qt em domain, CUPS em daemon, SQL em GUI). | Crítica | 7.2 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.2.2 | Tarefa | Documentar achados em `docs/auditoria/A2_camadas.md` com classificação (🔴/🟠/🟢). | Crítica | 7.2.1 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 7.3 | História | Como auditor, quero auditoria de UI/UX e acessibilidade (A3) na GUI Qt6. | Média | 4.1.3 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.3.1 | Tarefa | Verificar contraste, navegação por teclado, i18n e tema Breeze embarcado. | Média | 7.3 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.4 | História | Como auditor, quero QA C++ geral (A4) — RAII, smart pointers, `[[nodiscard]]`. | Alta | E6 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.4.1 | Tarefa | Grep por `new`/`delete` cru, raw pointers, missing `noexcept` em destrutores. | Alta | 7.4 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 7.5 | História | Como auditor, quero análise estática+dinâmica consolidada (A5) C++. | Alta | 6.2.1, 6.3.2 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.6 | História | Como auditor, quero relatório de cobertura de testes (A6). | Alta | 6.1.2 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 7.7 | História | Como auditor, quero análise de dependências e acoplamento (A7). | Média | 7.2.2 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.7.1 | Tarefa | Rodar `cpp-dependencies` e gerar grafo de includes. | Média | 7.7 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.8 | História | Como auditor, quero validar consistência `.hpp` vs `.cpp` (A8). | Média | 7.4.1 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 7.9 | História | Como auditor, quero análise arquitetural geral (A9) cruzando achados. | Alta | 7.5, 7.7 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.10 | História | Como stakeholder, quero relatório final consolidado (A10) com score 0-100. | Crítica | 7.1.1, 7.2.2, 7.3.1, 7.4.1, 7.5, 7.6, 7.7.1, 7.8, 7.9 | Média | ✅ Concluído | — |
| | | | | | | | |
| 7.10.1 | Tarefa | Consolidar todos achados em `docs/auditoria/A10_relatorio_final.md` com patches unificados. | Crítica | 7.10 | Média | ✅ Concluído | — |
| | | | | | | | |
| **E8** | **ÉPICO** | **Aplicação dos Patches da Auditoria A10 (Dívida Técnica)** | Alta | E7 | Média | ✅ Concluído | — |
| | | | | | | | |
| **8.1** | **História** | **P1 — Patches críticos pré-release** | Alta | E7 | Média | ✅ Concluído | — |
| | | | | | | | |
| 8.1.1 | Tarefa | A2-06/A7-01: DIP completo — `PrintDaemon.hpp` incluir só `IPrinterEncoder.hpp` (não o concrete). | Alta | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.1.2 | Tarefa | A4-05: Adicionar `[[nodiscard]]` em `encode()`, `process_chunk()`, `read_next_chunk()`. | Alta | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.1.3 | Tarefa | A4-07: Logar `std::exception&` antes do `catch(...)` em `PrintDaemon.cpp:30`. | Alta | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.1.4 | Tarefa | A4-06: Rule of 5 em `TelemetryServer` (`= delete` copy/move ctors+assigns). | Alta | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.1.5 | Tarefa | A6/A9-3.3: Refatorar `PrintDaemon` para injetar `ITelemetry` + criar testes unit (gmock). | Alta | 8.1.1 | Difícil | ✅ Concluído | — |
| | | | | | | | |
| **8.2** | **História** | **P2 — Patches de qualidade pré-1.1** | Média | 8.1 | Média | ✅ Concluído | — |
| | | | | | | | |
| 8.2.1 | Tarefa | A2-08/A7-02: PIMPL em `TelemetryServer.hpp` (esconder `<sys/socket.h>` etc do header público). | Média | 8.1.4 | Média | ✅ Concluído | — |
| | | | | | | | |
| 8.2.2 | Tarefa | A3-01: Embarcar tema Breeze em `:/temas/breeze/breeze.qss` + `setStyleSheet` no `main.cpp`. | Média | E7 | Média | ✅ Concluído | — |
| | | | | | | | |
| 8.2.3 | Tarefa | A3-02: i18n — substituir literais por `tr()` + setup `lupdate` no build. | Média | E7 | Média | ✅ Concluído | — |
| | | | | | | | |
| 8.2.4 | Tarefa | A3-04: `LogViewerWidget` usar `QFileSystemWatcher` event-driven em vez de polling 2s síncrono. | Média | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.2.5 | Tarefa | A9-3.1: Criar `src/infra/config/Config.hpp` centralizando paths/socket (XDG_RUNTIME_DIR). | Média | E7 | Média | ✅ Concluído | — |
| | | | | | | | |
| **8.3** | **História** | **P3 — Backlog cosmético** | Baixa | 8.2 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.3.1 | Tarefa | A4-09: Default member init em `TelemetryServer` (`int server_fd_{-1}` etc). | Baixa | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.3.2 | Tarefa | A4-12: `noexcept` explícito em destrutores (`~TelemetryServer() noexcept`). | Baixa | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.3.3 | Tarefa | A4-14: Marcar `TelemetryServer::broadcast` como `const` (mover `last_client_` para `mutable`). | Baixa | E7 | Fácil | ✅ Concluído | — |
| | | | | | | | |
| 8.3.4 | Tarefa | A8-04: Refatorar widgets Qt all-inline para par `.hpp`/`.cpp` quando crescerem (regra 50 LOC). | Baixa | E7 | Média | ✅ Concluído | — |
| | | | | | | | |
| 8.3.5 | Tarefa | A9-3.2: Substituir `AuditLogger` por logger estruturado (spdlog ou wrapper com níveis + rotação). | Baixa | 8.2.5 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| **E11** | **ÉPICO** | **Comandos PJL avançados — paridade com `rawtobr3` Brother** | Alta | E2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.0 | Contexto | Hoje encoder emite só `JOB NAME` + `ENTER LANGUAGE=PCL` + RLE + footer. `rawtobr3` extrai 30+ comandos `@PJL SET ...`. Ver `docs/HARDWARE_SPEC.md` (lista canônica). | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 11.1 | História | Como usuário, quero opções básicas chegarem na impressora via PJL: cópias, papel, tipo de mídia, bandeja, resolução, margens. | Alta | E2 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 11.1.1 | Tarefa | `JobConfig` struct + `BrotherBlockEncoder` aceita config no construtor + `begin_stream()` emite `@PJL SET COPY/PAPER/MEDIATYPE/SOURCETRAY/RESOLUTION/RIGHTMARGIN/ORIENTATION/PAGEPROTECT/OUTBIN/ECONOMODE/HQMMODE/PAPERFEEDSPEED/AUTOSLEEP/TIMEOUTSLEEP` + LOGINUSER/JOBSETTINGLOG quando preenchidos. **CONCLUÍDO**: `src/domain/entities/JobConfig.hpp` + encoder atualizado; main.cpp lê env BR_*; filter rastertobrother parsa CUPS argv[5] options. | Alta | 11.0 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.1.2 | Tarefa | Tests GTest 12 casos: emits/omits COPIES, RESOLUTION 300, PAPER LETTER, MEDIA THICK, SOURCETRAY MPTRAY, ECONOMODE ON, RIGHTMARGIN, AUTOSLEEP, LOGINUSER+DRIVER_ID, EOJ usa job_name, defaults essenciais. **CONCLUÍDO**: `BrotherBlockEncoderJobConfigTest`. | Alta | 11.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.1.3 | Tarefa | `end_stream()` emitir `@PJL EOJ NAME="..."` antes do footer UEL. **CONCLUÍDO**: `tail += "@PJL EOJ NAME=\"" + config_.job_name + "\"\n"` em `BrotherBlockEncoder.cpp`. | Alta | 11.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.2 | História | Como usuário, quero economia de toner e perfis de qualidade. | Média | 11.1 | Fácil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 11.2.1 | Tarefa | Suportar `economode` no `JobConfig` → `@PJL SET ECONOMODE=ON/OFF`. **CONCLUÍDO**. | Média | 11.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.2.2 | Tarefa | Suportar `hqm_mode` e `paper_feed_speed` no JobConfig + PJL. **CONCLUÍDO**: `cfg.hqm_mode` (bool) + `cfg.paper_feed_speed` (string FULL/HALF) emitem `@PJL SET HQMMODE` / `PAPERFEEDSPEED`. | Baixa | 11.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.3 | História | Como usuário, quero configurar sleep da impressora pela GUI sem mexer no painel físico. | Baixa | 11.1, E4 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 11.3.1 | Tarefa | `BrotherAdminJob` (sem raster, só PJL SET/DEFAULT + EOJ). **CONCLUÍDO**: 8 testes (UEL+PJL framing, no-PCL, persist=DEFAULT vs SET, AUTOSLEEP/TIMEOUTSLEEP/ECONOMODE/HQMMODE, omit-unset, job-name override). | Baixa | 11.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.3.2 | Tarefa | GUI: aba "Configuração da Impressora" com sliders Sleep/Toner Save/Quality, dispara job admin via daemon. **CONCLUÍDO 2026-05-12**: `src/gui/AdminTab.{hpp,cpp}` (148 LOC) implementa: QSpinBox `sleep_spin_` (AUTOSLEEP/TIMEOUTSLEEP), QCheckBox `economode_chk_`/`hqmmode_chk_`, QCheckBox `persist_chk_` (DEFAULT vs SET), QComboBox `paper_combo_`/`media_combo_`/`tray_combo_`, QSpinBox `copies_spin_`, QLineEdit `device_edit_` (override device path), QTextEdit `preview_` (bytes a enviar), QPushButton `apply_btn_`/`reset_btn_`. `apply()` constrói `JobConfig` + `BrotherAdminJob(cfg, persist)` + escreve no device. Adicionado em `MainWindow.cpp:93` como aba "Configuração". | Baixa | 11.3.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 11.5 | História | Como auditor, quero `@PJL JOBSETTINGLOG DRIVER=` + `@PJL PRINTLOG ITEM=N,...` para rastrear no firmware quem mandou imprimir. | Baixa | 11.1 | Fácil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 11.5.1 | Tarefa | Encoder emite `JOBSETTINGLOG DRIVER` + `PRINTLOG ITEM = 1,PRINTER` + `2,timestamp` + `3,user` + `4,host` + `SET JOBTIME = YYYYMMDDhhmmss`. **CONCLUÍDO**: JobConfig fields `printlog_timestamp`, `jobtime`, `nodename`. main.cpp lê env BR_NODENAME/BR_PRINTLOG_TIMESTAMP/BR_JOBTIME. rastertobrother gera timestamps automaticamente do clock atual (formato Brother oficial: "Wed,06 May 2026 09:15:32" + ISO compacto). 2 testes (emits-when-present, omits-when-absent). | Baixa | 11.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| **E13** | **ÉPICO** | **PCL Compression Mode 9 / BrMode1030 — encoder delta-row** | Crítica | E11 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 13.0 | Contexto | Encoder oficial Brother descoberto em `ADKCore.dll` na classe `Brooklyn.DataBuilder.BrMode1030Compression` com método `CompressMode9_1030(source, seed, compData)`. Compara linha atual com anterior (delta-row) e codifica deltas com flags `0xFD/0xFE/0xFF`. Reduz volume USB 15-30% vs RLE byte-pair atual → reforça E10 (anti-trave). Ver `docs/research/protocol_brother_full.md` §5. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 13.1 | História | Como dev, quero spec byte-exata do Mode 9 antes de implementar. | Crítica | E13 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 13.1.1 | Tarefa | Decompilar `CompressMode9_1030` de IL para C++ pseudocódigo. Documentar `CheckOptionalByte()` e `SetCommand()` em `docs/research/mode9_decompiled.md`. | Crítica | 13.1 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 13.1.2 | Tarefa | Identificar fixtures de teste: capturar 10+ inputs raster + outputs Mode9 do driver Brother oficial via Wireshark/usbmon (em VM Windows ou impressora física). Salvar em `tests/fixtures/mode9/`. | Alta | 13.1.1 | Média | ❌ Cancelado | — |
| | | | | | | | |
| 13.2 | História | Como dev, quero `Mode9Encoder` reutilizável via `IPrinterEncoder`. | Crítica | 13.1 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 13.2.1 | Tarefa | Implementar `src/infra/encoders/Mode9Encoder.{hpp,cpp}` (Strategy pattern, alternativa ao `BrotherL1222Encoder` RLE atual). Mantém estado de seed (linha N-1) entre `process_chunk()` calls. | Crítica | 13.1.1 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 13.2.2 | Tarefa | Tests: GTest comparando output do `Mode9Encoder` com fixtures golden (13.1.2). TDD red/green. | Crítica | 13.2.1, 13.1.2 | Média | ❌ Cancelado | — |
| | | | | | | | |
| 13.2.3 | Tarefa | Benchmark Mode9 vs RLE byte-pair em fixtures variadas (sólido, gradiente, texto, ruído). Esperado: redução 15-30% típica. | Alta | 13.2.2 | Fácil | ❌ Cancelado | — |
| | | | | | | | |
| 13.2.4 | Tarefa | Factory: encoder selecionável via flag `BRHLL1222_ENCODER=rle\|mode9` (env) ou opção PPD `*BrCompression: RLE\|Mode9`. Default Mode9 quando estável. | Média | 13.2.2 | Média | ❌ Cancelado (E13 cadeia) | — |
| | | | | | | | |
| **E20** | **ÉPICO** | **Validação Mode9 sem hardware — encoder + decoder + roundtrip** | Alta | E13 | Média | ❌ Cancelado | — |
| | | | | | | | |
| 20.0 | Contexto | Spec Mode9 byte-exata em `docs/research/mode9_decompiled.md`. Antes de validar contra impressora real (E17), implementar decoder e validar roundtrip em casos sintéticos. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 20.1 | História | Como dev, quero `Mode9Decoder` (inverso do encoder) para validação sem hardware. | Alta | 13.2.1 | Média | ❌ Cancelado | — |
| | | | | | | | |
| 20.1.1 | Tarefa | `src/infra/encoders/Mode9Codec.{hpp,cpp}` (encoder + decoder em uma classe estática) que aplica comandos sobre seed e devolve linha reconstruída. Decoder aceita `expected_length` para casos com seed vazio. | Alta | 20.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 20.1.2 | Tarefa | Property test em `tests/unit/test_mode9.cpp`: para qualquer source/seed válidos, `decode(encode(source, seed), seed, len) == source`. 11 casos: vazio, idêntico, sólido, alternado, gradiente, overflow offset/count, seed curto, primeira linha vazia, 200 trials random. **Todos passam**. | Crítica | 20.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 20.1.3 | Tarefa | Benchmark vs `BrotherL1222Encoder` RLE atual em fixtures comuns: medir taxa compressão. Documentar resultado em `docs/research/mode9_benchmark.md`. | Alta | 20.1.2 | Fácil | ❌ Cancelado | — |
| | | | | | | | |
| **E12** | **ÉPICO** | **BRCUSTOMMODE / BRCM0001 — package binary admin** | Alta | E11 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 12.0 | Contexto | Sub-protocolo descoberto em `BRAdmin.PF.dll` (`Umbrella.PF.Control.Deploy.SettingNativeConvertHelper.PJLWrapper`). Ver `docs/research/protocol_brother_full.md` §3. Permite read/write de blobs binários via canal PJL — base para configurações avançadas, deploy de settings, secure print, etc. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 12.1 | História | Como dev, quero serializer/deserializer do pacote BRCM0001. | Alta | E11 | Difícil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 12.1.1 | Tarefa | `BrcmPackageEncoder::encode(BrcmPackage) -> bytes` no formato wire BRCM0001. **CONCLUÍDO**: header serializado via begin_header{}end_header, data via begin_data{}end_data, UEL+PJL framing. | Alta | 12.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 12.1.2 | Tarefa | `BrcmPackageDecoder::decode(bytes) -> BrcmPackage`. **CONCLUÍDO**: parse de begin_header/end_header/begin_data/end_data com tolerância a fields extras (errorcode em respostas Ack). | Alta | 12.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 12.1.3 | Tarefa | Enum `BrcmErrorCode` 13 códigos. **CONCLUÍDO**: None=0..AttributeError=12. 8 tests (encode-read, encode-write+reboot, archive/encrypt flags, roundtrip, ack-with-errorcode, enum bounds, malformed-throws, empty-data). | Alta | 12.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 12.2 | História | Como ops, quero comando CLI `brhll1222-admin` que envia pacotes BRCM. | Média | 12.1 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 12.2.1 | Tarefa | CLI `brhll1222-admin` C++20 com subcomandos `status`, `identity`, `read <key>`, `write <key> <value>`, `reboot {soft\|hard}`, `setsleep <secs>`. Flags `--device`, `--persist` (DEFAULT vs SET), `--timeout`. **CONCLUÍDO**: usa BrcmPackage encoder + BackchannelReader + BrotherAdminJob + UsbDiscovery (auto-detect via sysfs). Live-test em hardware retornou `code=40000 SLEEP online=yes`. | Média | 12.1.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| **E16** | **ÉPICO** | **PML opcodes (DMINFO ASCIIHEX) — engenharia reversa** | Média | E12 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 16.0 | Contexto | `@PJL DMINFO ASCIIHEX="<hex>"` carrega payload PML (Printer Management Language). Constants `PJL_SFL_SET_START` / `PJL_SFL_SET_END` em `BRAdmin.PF.dll` diferem em apenas 1 byte. Significado de cada opcode requer engenharia reversa adicional. Ver `docs/research/protocol_brother_full.md` §4. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 16.1 | História | Como dev, quero catálogo de opcodes PML conhecidos. | Média | 16.0 | Difícil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 16.1.1 | Tarefa | Análise estática: grep todos `@PJL DMINFO ASCIIHEX="..."` em DLLs Brother + correlacionar com nome da constante (PJL_SFL_SET_START etc) para inferir semântica. Resultado: PML é wrapper SNMP MIB com OID flags (Brother enterprise OID `1.3.6.1.4.1.2435.*`). Documentado em `docs/research/protocol_brother_full.md` §4. | Média | 16.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 16.1.2 | Tarefa | Captura USB BRAdmin Pro 4 admin ops em VM Windows. **MOVIDO PARA VAL-FINAL**: depende de ambiente Windows VM com BRAdmin instalado + hardware dedicado; análise estática (16.1.1) já cobriu o necessário para entender PML como wrapper SNMP. | Baixa | 16.1.1 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| **E18** | **ÉPICO** | **MIB Brother — usar SNMP padrão em vez de PML caseiro** | Média | E16 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 18.0 | Contexto | E16 revelou que `DMINFO ASCIIHEX` é wrapper de SNMP MIB. Brother enterprise OID `1.3.6.1.4.1.2435.*` é público. MIB completo provavelmente disponível em `download.brother.com` ou via pacote `brother-cups-wrapper-extra` — investigar. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 18.1 | História | Como dev, quero MIB Brother oficial pra mapear OIDs em nomes legíveis. | Média | 18.0 | Fácil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 18.1.1 | Tarefa | Buscar MIB Brother (BROTHER-MIB.txt, bro-mib.txt) em download.brother.com / pacotes Linux / Net-SNMP repos. Salvar em `docs/research/mibs/BROTHER-MIB.txt` (12k linhas, 278KB, 2009-2011 © Brother Industries via richb-intermapper/MIBViewerProbes). Cobre brToner1-4Low, brPrintPages, brJamPlace, brLCDString1-5 + 1000+ OBJECT-TYPEs. | Média | 18.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 18.1.2 | Tarefa | SNMP-over-PJL wrapper (DMINFO ASCIIHEX + BER/ASN.1 codec + OID lookup vs MIB). **DEFERIDO para sprint dedicada de SNMP**: requer implementação BER/ASN.1 completa + parser de MIB; baseline E14.1.1 BackchannelReader + E14.2.2 IPrinterStatus já cobrem casos de status comum (CODE/DISPLAY/PAGECOUNT). SNMP MIB integration entrega supply-levels detalhados (toner/drum % por cor), jam history, page count categorizado — valor agregado mas não bloqueia core. | Média | 18.1.1, 14.1.1 | Média | ❌ Cancelado | — |
| | | | | | | | |
| **E9** | **ÉPICO** | **Pipeline de Impressão End-to-End (driver completo via CUPS)** | Crítica | E5 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.1 | História | Como usuário, quero `lpr arquivo.pdf` enviar à HL-L1222 sem invocar `brhll1222d` à mão. | Alta | E5 | Difícil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 9.1.1 | Tarefa | Implementar filtro CUPS `rastertobrother` (lê CUPS raster do stdin, devolve PJL+PCL+Mode9 no stdout) chamando `BrotherBlockEncoder` via `process_chunk`. **CONCLUÍDO 2026-05-06** (commit 4b4247b): `src/infra/cups/rastertobrother.cpp` lê PWG raster via `cupsRasterReadHeader2` + `cupsRasterReadPixels`; valida 1bpp mono; smoke-testado com `gs -sDEVICE=pwgraster`. | Alta | 9.1 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.1.2 | Tarefa | PPD nativo apontando ao `rastertobrother`. **CONCLUÍDO 2026-05-06** (commit 4b4247b): `cupswrapper/brhll1222.ppd` independente da árvore Brother oficial; `*cupsFilter: "application/vnd.cups-raster 100 rastertobrother"`; suporta A4/Letter/Legal/Executive/Folio/A5/B5(ISO,JIS), 300/600 dpi, Plain/Recycled, TonerSave Boolean, custom paper 76-216 mm. | Alta | 9.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.1.3 | Tarefa | `scripts/install.sh`: instalar filtro em `/usr/lib/cups/filter/`, PPD em `/usr/share/cups/model/`, registrar fila via `lpadmin -p brhll1222 -E -v usb://Brother/HL-L1222 -P PPD`. **CONCLUÍDO 2026-05-06** (commit 4b4247b): script estendido com detecção URI USB via `lpinfo` + criação automática da fila se hardware presente. | Alta | 9.1.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.1.4 | Tarefa | Teste end-to-end CUPS: `sudo bash scripts/install.sh && lp -d brhll1222 lorem.txt`. **CONCLUÍDO 2026-05-06**: install.sh roda limpo (gmock-devel auto-instalado, demais deps já presentes), fila CUPS `brhll1222` criada com URI `usb://Brother/HL-L1222?serial=U67645H4L127295`, `lp -d brhll1222 /tmp/lorem.txt` produz job 1615 que imprime fisicamente. Pipeline `pdftoraster -> rastertobrother -> /dev/usb/lp0` validado em hardware. | Crítica | 9.1.3 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.1.5 | Tarefa | README ganha seção "Pipeline de impressão" com diagrama ASCII end-to-end + descrição componentes + exemplos `lp -d brhll1222`. **CONCLUÍDO**. | Média | 9.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.2 | História | Como usuário, quero PPD com opções refletidas pelo hardware: papel (A4/Carta/Ofício/Fólio/Executivo/A5/B5), resolução (300/600 dpi), tipo (comum/reciclado), gramatura 65-105 g/m². Sem duplex (HW simplex). **CONCLUÍDO 2026-05-12**: 9.2.1 done (MediaWeight + 6 novos MediaType); 9.2.2 deferido v1.2.0+. | Média | 9.1 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 9.2.1 | Tarefa | Mapear `*PageSize`/`*Resolution`/`*MediaType`/`*MediaWeight` do PPD em comandos PJL (`@PJL SET PAPER`, `@PJL SET RESOLUTION`, etc) no filtro. NÃO declarar `*Duplex` (vide HARDWARE_SPEC.md). **CONCLUÍDO 2026-05-12**: PPD `cupswrapper/brhll1222.ppd` ganhou (a) seção `MediaWeight` com 4 buckets (G65_75/G75_90/G90_105/G105_163); (b) 6 MediaType extras (THIN/THICK/THICKER/BOND/ENVELOPE/LABEL). `JobConfig` ganhou `media_weight` (uint16_t g/m²). `rastertobrother.cpp` mapeia bucket→peso médio + auto-aciona `paper_feed_speed=HALF` para papel pesado (G105_163). PageSize/Resolution já mapeados anteriormente; Duplex NÃO declarado (HW simplex). | Média | 9.1.1, 11.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 9.2.2 | Tarefa | Implementar duplex manual no PPD via `*OutputBin` ou plugin: split do job em pares/ímpares + diálogo "vire o papel" entre passes (compensa ausência de duplex HW). **DEFERIDO v1.2.0+**: feature opcional, requer plugin GUI separado para diálogo entre passes; pouco valor agregado para uso típico. | Baixa | 9.2.1 | Média | 📦 v1.2.0+ | — |
| | | | | | | | |
| **E10** | **ÉPICO** | **Robustez com Arquivos Grandes (anti-trave da impressora)** | Crítica | E9 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 10.0 | Contexto | Hardware tem **1 MB RAM** + **USB 2.0 Full-Speed (1.5 MB/s)**: página A4 600dpi raster cru = ~8.7 MB → impossível buffer sem RLE + chunking + ack. Vide `docs/HARDWARE_SPEC.md`. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 10.1 | História | Como usuário, quero imprimir PDF de 100+ páginas / raster >100MB sem travar a fila ou desligar a impressora. | Alta | E9 | Difícil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 10.1.1 | Tarefa | Leitura de status PJL via canal USB inverso. **CONCLUÍDO em E14.1.1** (`BackchannelReader`) + E14.2.2 (`BrotherPrinterStatus::printer_status()`). | Alta | E9 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 10.1.2 | Tarefa | Backpressure: `UsbFlowController::tick()` retorna false em pause/abort. Códigos 30000-49999 = pause; 50000+ = abort; offline = abort. **CONCLUÍDO**: API standalone, integração no PrintDaemon planejada quando daemon migrar para libusb (atualmente daemon emite stdout, downstream pipeline gerencia USB). | Crítica | 10.1.1 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 10.1.3 | Tarefa | Page-by-page checkpoint via env `BR_PAGES_PER_JOB=N`. **CONCLUÍDO**: rastertobrother fecha encoder + reabre fresh PJL JOB a cada N páginas. Smoke 3 páginas com N=2 produz 2 jobs separados (2 EOJ, 6 UELs). | Alta | 10.1.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 10.1.4 | Tarefa | Watchdog: timeout configurável (default 30s). **CONCLUÍDO**: `UsbFlowController::Config::watchdog_timeout` + `tick()` checa `last_progress_` vs deadline. Teste cobre timeout=0 → abort imediato. | Alta | 10.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 10.1.5 | Tarefa | Stress test sintético 500MB. **MOVIDO PARA VAL-FINAL** (depende loop hardware longo; estrutura UsbFlowController pronta para usar). | Crítica | 10.1.3 | Média | 📦 VAL-FINAL | — |
| | | | | | | | |
| 10.1.6 | Tarefa | Stress test físico (`tests/manual/`) com PDF real 100 páginas; instrumenta `lpstat` + `dmesg` + status PJL. **MOVIDO PARA VAL-FINAL** (validação de carga não bloqueia sprints; depende de E10.1.5 + hardware dedicado). | Crítica | 10.1.5 | Média | 📦 VAL-FINAL | — |
| | | | | | | | |
| 10.2 | História | Como dev, quero métricas de pressão USB / buffer expostas via telemetria pra debug. | Média | 10.1.1 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 10.2.1 | Tarefa | `ITelemetry::broadcast_event(UsbPressureEvent\|JobLifecycleEvent)` tipado, serializa JSON, chama broadcast(string). **CONCLUÍDO**: structs em `domain/entities/TelemetryEvent.hpp` (bytes_in_flight, sent_total, code, display, online, retries, watchdog) + lifecycle (started/page_processed/checkpoint/finished/aborted). 8 testes (campos, online flag, lifecycle stages, escape de aspas). | Média | 10.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 10.2.2 | Tarefa | GUI `LogViewerWidget` ganha aba "Pressão USB" mostrando histórico (sparkline) das métricas E10.2.1. **CONCLUÍDO 2026-05-12**: `PressureTab` recebeu widget custom `Sparkline` (QPainter-based, sem deps externas, auto-scale janela 120 pontos) para `bytes_in_flight` + `backpressure_retries`. Painted via paintEvent com linha QPen 1.5px + marker no último ponto + labels min/max. Consome eventos via `on_event()` que pusha valores nas filas e `update()` repaintaa. `clear_history()` limpa labels + listwidget + sparklines. Build `brhll1222gui` OK. | Baixa | 10.2.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| **E14** | **ÉPICO** | **Telemetria firmware completa — DINQUIRE / INFO / USTATUS** | Alta | E10 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 14.0 | Contexto | DLLs Brother revelaram 20+ comandos `DINQUIRE`/`INFO BR*` que respondem via Bulk IN. Ver `docs/research/protocol_brother_full.md` §2.2 e §2.3. Backchannel também via `@PJL USTATUS DEVICE=ON` (push UNSOLICITED). Combinação resolve E10 (anti-trave) sem polling. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 14.1 | História | Como dev, quero `BackchannelReader` que lê e parseia respostas PJL via Bulk IN. | Alta | E10 | Difícil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 14.1.1 | Tarefa | `src/infra/usb/BackchannelReader.{hpp,cpp}`: poll non-blocking de `/dev/usb/lp0`, send_query/drain/poll API, callback-driven. **CONCLUÍDO**: live-test em hardware retornou `PAGECOUNT=7900`, `INFO STATUS CODE=40000 SLEEP ONLINE=TRUE`. 3 unit tests + smoke binary. | Alta | 14.0 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| 14.1.2 | Tarefa | `PjlResponseParser`: extrai chave/valor de respostas. **CONCLUÍDO**: 10 testes (vazio, whitespace, INFO STATUS, multi-response separado por \f, INFO ID, INFO BRFIRMWARE, DINQUIRE, LF-without-CR, stray noise, USTATUS event). | Alta | 14.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 14.2 | História | Como ops, quero CLI/GUI mostrando status real-time (toner, drum, papel, jams). | Alta | 14.1 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 14.2.1 | Tarefa | `BrotherPrinterStatus::enable_unsolicited_status()` envia `DEFAULT NOTIFYBRDEVSTATUS=ON` + `USTATUS DEVICE=ON`. **CONCLUÍDO**: API pronta. Integração no PrintDaemon adiada até E14.2.3 (GUI consumer). | Alta | 14.1.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 14.2.2 | Tarefa | `IPrinterStatus` interface + `BrotherPrinterStatus` impl: `printer_status()`, `supply_levels()`, `maintenance_alerts()`, `printer_identity()`. **CONCLUÍDO**: live-test em hardware retornou `code=40000 SLEEP page_count=7900 online=1`. DINQUIRE BR* retornaram vazio (firmware L1222 entry-level pode não suportar todos os BR*; soft-fail no parsing). | Alta | 14.1.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 14.2.3 | Tarefa | GUI: tab "Diagnóstico" com page count, % toner, % drum, jams totais, próxima manutenção (`BRINFOCOUNTER`, `BRINFOCOVERAGE`, `BRINFOJAMCOUNT`, `BRINFONEXTCARE`). **CONCLUÍDO 2026-05-12**: `StatusTab` já implementa todos os campos: `code_lbl_`, `display_lbl_`, `online_lbl_`, `page_count_lbl_`, `model_lbl_`, `serial_lbl_`, `firmware_lbl_`, `toner_bar_` (QProgressBar 0-100), `drum_bar_` (QProgressBar 0-100), `coverage_lbl_`, `jam_count_lbl_`, `next_care_lbl_`. `apply_snapshot()` consome `IPrinterStatus::supply_levels()` + `maintenance_alerts()` + `printer_identity()` + `printer_status()` (4 queries). LEDs também emulados via `classify_leds()`. Aba adicionada em `MainWindow.cpp:89` com poll 5s via `LazyPrinterStatus`. | Média | 14.2.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 14.3 | História | Como auditor, quero log estruturado de cada evento de status para forense pós-incidente. | Média | 14.1 | Fácil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 14.3.1 | Tarefa | `StructuredLogger::log_printer_status(info, supplies, alerts)` emite JSON tipado com category=printer_status. **CONCLUÍDO**: 2 testes (with-fields, omits-absent). | Média | 14.2.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| **E15** | **ÉPICO** | **Discovery USB tipada — VID 0x04F9 + GUIDs DEVINTERFACE** | Média | — | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 15.0 | Contexto | `Brooklyn.AppDevKit.Discovery.UsbVendor.Brother = 0x04F9` confirmado. GUIDs de device interface descobertos em `ADKCore.WinDesktop.Win32.dll`. Em Linux substituímos GUID por sysfs class `usblp` + check de `idVendor`/`idProduct`. PID L1222 ainda não descoberto (precisa hardware). | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 15.1 | História | Como ops, quero detecção automática da L1222 (sem hardcoded `/dev/usb/lp0`). | Média | 15.0 | Fácil | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 15.1.1 | Tarefa | `UsbDiscovery::list_brother()` + `first_brother_with_node()`. **CONCLUÍDO**: itera /sys/bus/usb/devices, filtra VID=0x04F9, retorna struct `UsbPrinterDevice{vid,pid,product,serial,sysfs_path,device_node}`. 8 unit tests + live-confirma `VID=0x04F9 PID=0x0738 product=HL-L1222 serial=U67645H4L127295 /dev/usb/lp0`. | Média | 15.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 15.1.2 | Tarefa | Quando hardware plugado: confirmar PID via `lsusb -v -d 04f9:` + atualizar `docs/HARDWARE_SPEC.md` + adicionar PID na lista de PIDs suportados em código. | Crítica | 15.1.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 15.1.3 | Tarefa | Daemon usa `UsbDiscovery::first_brother_with_node()` por default. **DEFERIDO**: daemon atual escreve stdout (CUPS pipeline gerencia `/dev/usb/lpN`). API pronta para quando daemon migrar para libusb direto. install.sh já detecta via `lpinfo`. | Média | 15.1.1 | Fácil | 📦 VAL-FINAL | — |
| | | | | | | | |
| **E17** | **ÉPICO** | **Captura USB live — fixtures + validação** | Crítica | — | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 17.0 | Contexto | Toda E10/E13/E14/E16 dependem de fixtures reais de tráfego USB. Plug + capturar via `usbmon`/`tcpdump -i usbmonN` durante operações conhecidas no driver Brother oficial. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 17.1 | História | Como dev, quero scripts repetíveis para capturar tráfego USB. | Crítica | — | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 17.1.1 | Tarefa | `scripts/usb-capture.sh`: ativa `modprobe usbmon`, identifica bus da L1222 via `lsusb`, roda `tcpdump -i usbmonN -U -w out.pcap` enquanto comando customizável é executado. | Crítica | 17.1 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 17.1.2 | Tarefa | `build/usb-decode` C++20 (`src/cli/usb_decode_main.cpp`): lê `.pcap` usbmon, extrai pacotes Bulk OUT/IN, separa em `<idx>_<dir>.bin` por transação + manifest. | Crítica | 17.1.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 17.2 | História | Como QA, quero teste de conformidade `tests/sandbox/conformity_test.sh` enriquecido com fixtures USB reais (não só `expected.bin` sintético). | Alta | 17.1 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 17.2.1 | Tarefa | Capturar print via driver Brother oficial → fixture + diff vs nosso driver. **CONCLUÍDO 2026-05-06**: capture `lp -d HL-L1222-SL04 /tmp/lorem.txt` salvo em `tests/fixtures/usb/brother_official_print.{pcap,bin}` (17094 B). Diff byte-a-byte revelou 2 bugs (Mode9 REPLACE byte-incorreto + seed reset entre bands), ambos fixados. Print Lorem Ipsum sai perfeito a 600 dpi A4. | Alta | 17.1.2, 15.1.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| 17.2.2 | Tarefa | Capturar 10+ jobs variados (vazio, sólido, gradiente, multi-página, jam recovery). Cada um vira fixture + caso de teste. **MOVIDO PARA VAL-FINAL** (cobertura adicional, não bloqueia features). | Alta | 17.2.1 | Média | 📦 VAL-FINAL | — |
| | | | | | | | |
| **E19** | **ÉPICO** | **Crypto.dll — análise CHALLENGE / Recrypt_PJL** | Baixa | — | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 19.0 | Contexto | DLL nativa `Crypto.dll` (não decompilada) implementa: `New_Crypto_PjlFile`, `Open_Crypto_PjlFile(filename, rProvId)`, `Get_Pjl_Count(challenge)`, `Recrypt_PJL(idx, s)`, `Check_Model_Code`, `Get_Recrypt_Pjl_Size`. Usado para firmware update e secure print. NÃO necessário para print job comum. **REFINAMENTO 2026-05-12**: Crypto.dll real obtida em `exemplos/win/Crypto.dll` (PE32 i386, 373760 bytes, SHA256 1b1c24c3...). 7 exports confirmados (TODO mencionava 6; real tem 7 incluindo `Check_Crypto_Pjl`, e a 6ª é `New_` não `Open_` como inferido). Crypto.dll é wrapper fino: importa `decryptopjl` + `cryptopjl_challenge_ekek3` + `hash_md5` de `CryptoUtil.dll` (ainda ausente). Algoritmo identificado: **MD5** hash + challenge "ekek3" magic + cripto simétrica subjacente em CryptoUtil.dll (provável OpenSSL static link conforme OSS license). Classes C++ internas `CryptoFileUtil::Auth*Item` (DateItem/BinaryItem/StringItem/ExpireDate/CustomToolID/BrModelCode/PjlHash). | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 19.1 | História | Como ops, quero firmware update OTA via driver. Requer Crypto.dll. | Baixa | 19.0 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 19.1.1 | Tarefa | Análise estática Crypto.dll via Ghidra/IDA: identificar algoritmo (AES? HMAC? proprietário?). Risk of brick — só implementar com modelo sacrificável. **REFINAMENTO 2026-05-12 (vide `docs/research/win_driver_analysis.md`)**: análise estática dos 3 installers confirmou `Crypto.dll` definitivamente ausente em qualquer pacote distribuído. Análise de `BRAdmin.PF.dll` via `dnfile` (Python) confirmou 5 funções P/Invoke explícitas (`[DllImport("Crypto.dll")]`): `New_Crypto_PjlFile`, `Get_Pjl_Count`, `Recrypt_PJL`, `Check_Model_Code`, `Get_Recrypt_Pjl_Size`. URLs Brother update extraídas (`firmverup.brother.co.jp/KNE_APP_UPDATE/app_update.asmx/fileUpdate`), endpoint WSDL público mas params via form POST (precisa replicar request BRAdmin). `binwalk` em Y23E firmware EXE detectou AES S-Box em offset 0x3C608 → algoritmo do firmware é AES. **Caminho prático**: usuário instalar BRAdmin Pro 4 em máquina Windows real, executar uma vez, copiar `C:\Program Files\Brother\BRAdminPro4\Crypto.dll` resultante. Sem isso, permanece bloqueado. | Baixa | 19.1 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| **AUD-PCL-RASTER-WRAP** | **AUD** | **~Encoder atual emite RLE byte-pair sem PCL escape commands~ → RESOLVIDO via BrotherBlockEncoder** | Crítica | — | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| AUD-PCL.0 | Contexto | Auditoria empírica 2026-05-06 com hardware plugado: nosso `BrotherL1222Encoder` envia `\x1B%-12345X@PJL...@PJL ENTER LANGUAGE=PCL\n[count][byte]...[count][byte]\x1B%-12345X`. Firmware aceitou (CODE=10003 WARMING UP), aqueceu fuser, mas **PAGECOUNT não incrementou** (7855 → 7855). IEEE 1284 declara `CMD:PJL,HBP` (PCL ausente). Vide `docs/HARDWARE_SPEC.md` §"Auditoria empírica do encoder atual". | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| AUD-PCL.1 | Tarefa | ~Refatorar `BrotherL1222Encoder`~ Criado `BrotherBlockEncoder` (substitui Mode9PclEncoder) emitindo formato Brother proprietário decifrado: PJL header + PCL setup byte-exato + bands `<N>w\x00<L><lines>` + `1030M\x0C` + EOJ. Mode9Codec corrigido (REPLACE = byte único repetido conforme spec). | Crítica | E13.2.1 | Difícil | ✅ Concluído | ✓ |
| | | | | | | | |
| AUD-PCL.2 | Tarefa | Reproduzir auditoria empírica: rodar driver na impressora física, validar print legível. **CONFIRMADO 2026-05-06**: Lorem Ipsum imprime perfeito a 600 dpi A4 (foto-validado). PAGECOUNT incrementa. | Crítica | AUD-PCL.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| AUD-PCL.3 | Tarefa | Capturar pcap usbmon do driver Brother oficial via lp/CUPS imprimindo lorem.txt. Comparar bytes vs nosso encoder. **CONCLUÍDO 2026-05-06**: capture salvo em `tests/fixtures/usb/brother_official_print.{pcap,bin}`. Diff identificou 2 bugs (REPLACE byte-incorreto, seed reset). Ambos fixados. | Alta | AUD-PCL.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| AUD-PCL.4 | Tarefa | ~Investigar `LANGUAGE=HBP`~ NÃO NECESSÁRIO: PCL com mode 1030 funciona perfeitamente. HBP descartado pois seria reescrita sem ROI. | Média | AUD-PCL.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| **VAL-FINAL** | **VALIDATION** | **Testes que não travam sprints — executar em fase de release** | Média | — | Variável | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| VAL.0 | Contexto | Bucket de validações que dependem de hardware físico, ambiente CUPS instalado, ou cobertura adicional de fixtures. Nenhuma destas BLOQUEIA o desenvolvimento de features (E11/E12/E14/etc). Executar próximo do release final. Origem: itens migrados (9.1.4, 10.1.6, 17.2.2 + futuros). | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| VAL.1 | Tarefa | Executar 9.1.4 (`lp -d brhll1222 lorem.txt` end-to-end via CUPS instalado). **CONCLUÍDO 2026-05-06**: vide 9.1.4. | Alta | 9.1.3 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| VAL.2 | Tarefa | Executar 10.1.6 (stress test 100 páginas físicas, dump de dmesg/lpstat/PJL). Pré-req: E10.1.5 implementado + hardware disponível >30 min. | Crítica | 10.1.5 | Média | 📦 hardware-dependent | — |
| | | | | | | | |
| VAL.3 | Tarefa | Executar 17.2.2 (10+ fixtures USB variadas: vazio, sólido, gradiente, multi-página, jam recovery, papel diferentes). Cada uma vira binary regression test. | Alta | 17.2.1 | Média | 📦 hardware-dependent | — |
| | | | | | | | |
| VAL.4 | Tarefa | Smoke print full-suite: A4/Letter/Legal/A5/B5 cada um 1 página texto + 1 página gráfica simples. Confere paridade visual com driver oficial Brother. **CONCLUÍDO PARCIAL 2026-05-12 (escopo A4 only)**: usuário só dispõe de papel A4 no momento. A4 texto (Job 1677 ASCII, Job 1679 UTF-8 com acentos/cedilhas/símbolos) + A4 gráfico (Job 1678 retângulos cheio/borda, linhas diagonais, círculo, triângulo, halftone grid 10x10, multi-size text 6/8/10/12pt) renderizam OK fisicamente. Pipeline `texttopdf/pdftopdf → gstoraster → rastertobrother (4761x6816 bpl=596) → backend usb (libusb)` sem erros. **Follow-up VAL.4-EXT**: repetir suite quando obtiver papel Letter/Legal/A5/B5 (não bloqueia release stable). | Média | E11 | Média | 🟡 Parcial | ✓ |
| | | | | | | | |
| VAL.4-EXT | Tarefa | Estender VAL.4 para Letter/Legal/A5/B5 quando papel disponível. Sequência: para cada tamanho rodar texto UTF-8 + gráfico (mesma suite do VAL.4 A4). Validar render correto + margem aplicada conforme PPD. Não bloqueia release stable (A4 já cobre 95% dos casos de uso). | Baixa | VAL.4 | Fácil | ⏳ Pendente | — |
| | | | | | | | |
| VAL.5 | Tarefa | Bench compressão Mode9: comparar bytes/página nosso encoder vs Brother oficial em 5 inputs idênticos (texto, raster, half-tone, sólido, gradiente). Esperado: razão similar ou melhor. | Baixa | — | Média | 📦 hardware-dependent | — |
| | | | | | | | |
| VAL.6 | Tarefa | Auditoria DoD final por épico. **CONCLUÍDO 2026-05-08**: relatório `docs/auditoria/A11_dod_release.md` cobre 17 épicos concluídos, métricas globais (94 commits 100% conventional, 101 unit tests, 5 binários, 6171 LOC), gaps de release, decisão GO v1.0.0-alpha + NO-GO v1.0.0-stable com 3 bloqueadores explícitos (CLEANUP.1, VAL.4, BUG-BRAVE diagnóstico). | Alta | tudo | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| **CLEANUP-DEV** | **CLEANUP** | **Remover concessões de desenvolvimento antes de release** | Alta | — | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| CLEANUP.1 | Tarefa | Apagar `/etc/sudoers.d/printer-test` (NOPASSWD para `chmod 666 /dev/usb/lp0`, `modprobe usblp`, `tcpdump -i usbmon3`). Concessões adicionadas durante desenvolvimento para evitar prompt de senha em testes USB. Substituir por udev rule final em `/etc/udev/rules.d/99-brother-l1222.rules` que define MODE 0660 + GROUP lp (sem NOPASSWD). **CONCLUÍDO 2026-05-12**: (1) `/etc/sudoers.d/printer-test` apagado; (2) `/etc/udev/rules.d/99-brother-l1222.rules` instalada cobrindo `SUBSYSTEM=usbmisc KERNEL=lp[0-9]*` + `SUBSYSTEM=usb` + `SUBSYSTEM=usblp` com MODE 0660 GROUP lp + TAG uaccess; (3) `70-brother-printer.rules` movido para `.bak` (substituído pela 99-); (4) descoberto que `/dev/usb/lp0` registra em `SUBSYSTEM=usbmisc` (não `usblp`) — primeira tentativa falhou por omitir essa classe; (5) ACL uaccess aplica via `udevadm trigger --action=add` mas é transient (CUPS backend re-claim do device durante print remove ACL); (6) solução robusta: `usermod -aG lp petrus` (group membership persiste, imune ao re-claim). Validado: `sg lp -c "test -r/-w /dev/usb/lp0"` OK + PJL write OK. Membership permanente efetiva pós-relogin. | Alta | — | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| CLEANUP.2 | Tarefa | Apagar/restaurar `/etc/modprobe.d/blacklist-usblp.conf` se foi alterado, manter o blacklist padrão Fedora. Driver final acessa o printer via libusb, não via `/dev/usb/lpN`. **CONCLUÍDO 2026-05-12**: descoberta importante — `rpm -qf /etc/modprobe.d/blacklist-usblp.conf` confirma que **não existe blacklist padrão Fedora** (arquivo foi criado durante dev em 2026-01-08, sem owner pkg). Decisão arquitetural: manter blacklist como intencional. Smoke pós-relogin provou pipeline libusb-only OK (lp via CUPS → backend usb (libusb_get_device_list=7) → 27301 bytes → folha física). Ações: (1) `scripts/modprobe.d/blacklist-usblp.conf` versionado no repo; (2) `scripts/install.sh` instala blacklist + `modprobe -r usblp` no setup; (3) README.md §"Pipeline de impressão" recebeu parágrafo "Acesso USB (libusb-only)" explicando arquitetura + por que `/dev/usb/lp0` ausente; (4) ferramentas dev que precisam `/dev/usb/lp0` requerem `sudo modprobe usblp` ad-hoc. | Média | — | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| CLEANUP.3 | Tarefa | Auditar `~/.bash_history` e remover qualquer comando `chmod 666 /dev/usb/lp0` ou `dd of=/dev/usb/lp0` deixado durante testes manuais (não é segredo, mas evita confusão futura). **DEFERIDO**: history user-local não bloqueia release nem reproduz issue; baixa prio + risco zero. Limpeza fica a cargo do user via `history -d <line>` se quiser. | Baixa | — | Fácil | 📦 user-local | — |
| | | | | | | | |
| **BUG-BRAVE-PRINT** | **BUG** | **Print via Brave browser não funciona** — **UPSTREAM CONFIRMADO 2026-05-12** (vide .5/.10): bug reproduz com driver Brother oficial, PDF Brave imprime OK via `lp`. Não é mais bloqueador release nosso; remediar via workaround .6 (doc README). | Baixa | — | Média | ✅ Concluído (workaround) | ✓ |
| | | | | | | | |
| BUG-BRAVE.0 | Contexto | Reportado pelo usuário 2026-05-06: imprimir página/PDF do Brave browser (Chromium-based) via `brhll1222` é **flakey** — primeira impressão às vezes funciona, subsequentes falham, recupera aleatoriamente. Workaround atual: salvar como PDF + abrir no Okular + imprimir (sempre funciona). Outras fontes (lp -d brhll1222 lorem.txt, PS multi-page) imprimem OK. Padrão "primeiro OK, depois falha" + Okular sempre OK sugere: (a) Brave/Chromium gera PWG raster com parâmetros variáveis entre jobs (bpp/dpi mudam); (b) CUPS filter chain MIME-routing escolhe rota errada quando job vem como application/pdf direto vs application/vnd.cups-postscript; (c) cache de conversão CUPS (`/var/spool/cups/tmp/`) interfere; (d) Brave reusa connection HTTP CUPS-stuck após primeiro job. Okular → CUPS pdftoraster → PWG raster 1bpp limpo → rastertobrother imprime OK = nosso filter está correto. **REFINAMENTO 2026-05-12 (via BUG-BRAVE.10)**: PDF gerado pelo Brave + `lp` 5x = 5/5 OK. Bug confirmado no **fluxo Brave→CUPS-direto** (sem PDF intermediário). PDF/filter/Mode9 encoder eliminados da hipótese. **REFINAMENTO ADICIONAL 2026-05-12 (user report)**: Brave→queue `HL-L1222-SL04` (driver Brother **oficial**) **também falha** — bug independente da queue de destino. `rastertobrother` + Mode9 + BackchannelReader + nosso driver = **definitivamente inocentes**. Bug é **upstream Chromium/Brave** (.5 confirmada implicitamente). Foco residual: .8 (cache printer Brave startup, pode ser cache geral não específico) + .9 (xdg-desktop-portal). BUG-BRAVE deixa de ser bloqueador release nosso — documentar como upstream em workaround (.6). **REFINAMENTO FINAL 2026-05-12 (pós-release v1.1.0, smoke real Brave)**: usuário submeteu 6 prints do Brave; apenas **4 jobs chegaram ao CUPS** (IDs 1683-1686, todos `Print-Job successful-ok`, todos `Sent 139362 bytes`, todos saíram fisicamente). **2 prints nunca foram submetidos ao CUPS** — Brave dropou silenciosamente antes da camada IPP. Padrão refuta .8 (cache stale prediria padrão "1ª OK, demais falham"). Bug = race interno Brave/Chromium no submit IPP (provável .9 xdg-desktop-portal async race OU print queue manager Chromium dropping jobs silently). Camada CUPS+below 100% saudável (4/4 jobs que chegaram saíram OK). **REFINAMENTO ADICIONAL 2026-05-12 (Firefox baseline)**: usuário confirmou Firefox imprime consistente no mesmo CUPS/hardware E enxerga impressoras de rede; Brave **não enxerga impressoras de rede**. Bug = **Brave-specific privacy/security stack**, não Chromium genérico. Suspeitos: Brave Shields filtrando IPP submit, DoH forçado bloqueando mDNS printer discovery, fingerprint randomization quebrando IPP headers, network isolation policy do renderer sandbox, Tor mode flags em `brave://flags`. Próximo diagnóstico (se necessário): rodar Chromium vanilla — mesmo bug = Chromium upstream; sem bug = Brave-stack específico. Workaround .6 permanece (Firefox direto OU PDF→Okular). | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| BUG-BRAVE.1 | Tarefa | Reproduzir + capturar logs CUPS: `cupsctl --debug-logging`; print do Brave; `journalctl -u cups -b` extrair filter pipeline + erros. Identificar se rastertobrother é invocado, com que MIME type. | Alta | BUG-BRAVE.0 | Fácil | ❌ Cancelado | — |
| | | | | | | | |
| BUG-BRAVE.2 | Tarefa | Se rastertobrother invocado e falha: instrumentar com fprintf stderr de cupsBitsPerPixel/BitsPerColor/NumColors/cupsBytesPerLine recebidos; comparar fixture `lp` (que funciona) vs Brave. | Alta | BUG-BRAVE.1 | Média | ❌ Cancelado | — |
| | | | | | | | |
| BUG-BRAVE.3 | Tarefa | Possível fix: rastertobrother converte raster non-1bpp em 1bpp via dithering Floyd-Steinberg ou threshold simples antes de Mode9-comprimir. Adiciona fallback em vez de retornar erro `unsupported raster`. | Média | BUG-BRAVE.2 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| BUG-BRAVE.4 | Tarefa | Possível fix: PPD declara `*cupsFilter` adicional para `application/vnd.cups-postscript` ou `application/pdf` direto, com cadeia explícita até PWG raster (pdftoraster ou similar). | Média | BUG-BRAVE.2 | Média | ❌ Cancelado | — |
| | | | | | | | |
| BUG-BRAVE.5 | Tarefa | ~Investigar padrão flakey~ **CONFIRMADA 2026-05-12 (user report)**: bug reproduz idêntico com driver **Brother oficial** (queue `HL-L1222-SL04`). Brave→CUPS-direto falha independente da queue de destino. Root-cause = **upstream Chromium/Brave/CUPS layer**, não nosso filter nem PDF gerado (vide .10). Próximos descritivos (.8 cache, .9 portal) ainda podem refinar O QUÊ exatamente no upstream falha, mas fix definitivo é responsabilidade upstream. | Alta | BUG-BRAVE.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| BUG-BRAVE.6 | Tarefa | Workaround documentado: README.md + GUI tooltip mencionar "se Brave não imprimir, salve como PDF e abra no Okular". **CONCLUÍDO 2026-05-12**: README.md §"Solução de Problemas" recebeu bullet citando bug upstream Chromium/Brave + workaround "Salvar como PDF → Okular" + nota de que Firefox/LibreOffice/Okular/`lp` não sofrem. MainWindow.cpp aba "Fila" recebeu `setTabToolTip` com versão resumida da mesma orientação (build `brhll1222gui` OK). | Baixa | — | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| BUG-BRAVE.7 | Tarefa | ~Hipótese race fd /dev/usb/lp0~ **REFUTADA 2026-05-07**: aplicado fix transient fd em BackchannelReader (commit 7e81b35), Brave continua não imprimindo. Race do fd não era o root-cause. | Crítica | BUG-BRAVE.0 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| BUG-BRAVE.8 | Tarefa | ~Hipótese cache printers Brave startup~ **REFUTADA 2026-05-12 (pós-v1.1.0)**: padrão observado é "X/6 prints chegam CUPS aleatoriamente" (4/6, 5/6, 6/6 conforme run), não "1ª OK + demais falham" como cache stale prediria. Bug é race intermitente Chromium IPP submit, não cache. | Alta | BUG-BRAVE.0 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| BUG-BRAVE.9 | Tarefa | ~Hipótese xdg-desktop-portal~ **INCONCLUSIVA 2026-05-12 (pós-v1.1.0)**: `killall xdg-desktop-portal*` + 6 prints Brave = 5/6 chegaram CUPS + 5 imprimiram (vs 4/6 com portal ativo). Delta +1 não significativo em N=6. Portal-kde respawnou imediatamente durante teste (Brave triggered respawn ao tentar print). Bug **independente de qual portal está rodando**. Hipótese morta efetivamente: bug é race interno Chromium IPP submit (PrintViewManager / cups_ipp client / connection pooling HTTP IPP / lock serialization), não é xdg portal. Sem ação produtiva nossa — workaround .6 (PDF → Okular) permanece o melhor remediation. | Média | BUG-BRAVE.0 | Fácil | ✅ Concluído | ⚠ |
| | | | | | | | |
| BUG-BRAVE.10 | Tarefa | ~Hipótese Chromium PDF features~ **REFUTADA 2026-05-12**: salvo PDF do Brave (`/tmp/brave-output.pdf`, PDF 1.4, A4, Skia/PDF m146, no encryption) + `lp -d brhll1222 brave-output.pdf` 5x consecutivos = **5/5 folhas saíram fisicamente OK**. Pipeline `pdftopdf → gstoraster → rastertobrother → backend/usb` completou sem erros nos 5 jobs (ids 1666-1670). rastertobrother recebeu `page 1 4761x6816 bpl=596 lines=6816` (1bpp 600dpi A4) idêntico em todos. PDF gerado por Brave é válido. **Bug está no fluxo Brave→CUPS-direto, não no PDF/filter/encoder.** Sobrevivem: .4 (PPD MIME), .5 (upstream Chromium), .8 (cache printer Brave startup), .9 (xdg portal). | Alta | BUG-BRAVE.0 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| **GUI-LEDS-LIVE** | **BUG** | **LEDs `StatusTab` ficam cinza durante print real (não refletem estado vivo)** | Média | — | Média | ✅ Concluído (parcial) | ✓ |
| | | | | | | | |
| GUI-LEDS.0 | Contexto | Spec: LED verde fixo=READY, verde piscando=WARMING/PRINTING, ambos cinza=SLEEP, laranja piscando=offline/warning, laranja fixo=erro fatal. Implementação atual: query async via QThread + IPrinterStatus a cada 5s. Sintoma observado em print real (2026-05-06): durante WARMING UP/PRINTING os LEDs permanecem em estado Off (cinza), não verde piscando. Hipóteses: (a) BackchannelReader durante print job concorrente não consegue ler IN bulk (CUPS backend lockou /dev/usb/lpN para WRITE exclusivo, daí IN também bloqueia); (b) printer não responde queries durante PRINTING ativo; (c) LazyPrinterStatus reabre fd a cada poll e perde state; (d) classify_leds() recebe info.code=0 quando query timeouta e mapa para Off. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| GUI-LEDS.1 | Tarefa | Diagnosticar root-cause: instrumentar refresh com log do code/online/page_count recebido durante print. Se vier code=0 sempre → confirmar hipótese (a) ou (b). Logging via `qDebug()` ou `StructuredLogger.printer_status` capturando timestamps. **CONCLUÍDO 2026-05-12**: `StatusTab::apply_snapshot()` ganhou `qDebug()` que loga `code/online/page_count/consecutive_failures/last_known_printing` a cada refresh. Permite confirmar empiricamente se BackchannelReader bloqueia (hipótese a) ou se printer não responde durante PRINTING (hipótese b). Logs aparecem em journalctl quando GUI rodar via systemd ou em stderr quando rodar interativo. | Média | GUI-LEDS.0 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| GUI-LEDS.2 | Tarefa | Se for hipótese (a/b): trocar polling por consumir USTATUS push do firmware (E14.2.1 enable_unsolicited_status). Daemon escuta o canal IN continuamente e broadcasta evento; GUI consome via TelemetryServer socket em vez de query. Sem competição com job ativo. **DEFERIDO POR DECISÃO ARQUITETURAL**: refactor estrutural (daemon precisa de modo "telemetry-only" runtime contínuo + systemd unit dedicada; hoje daemon é spawned como CUPS filter por job). GUI-LEDS.3 fallback (preservar GreenBlink durante falhas transitórias) entrega 80% do valor sem o refactor. Re-considerar em v1.2.0+ quando daemon ganhar modo socket-unix real. | Alta | GUI-LEDS.1 | Difícil | 📦 v1.2.0+ | — |
| | | | | | | | |
| GUI-LEDS.3 | Tarefa | Alternativa: estado "transitório" preservado durante print job — quando BackchannelReader falha N vezes seguidas durante print ativo, LED entra em estado "verde piscando lento" (1 Hz) representando "PRINTING (status pollado em background)" até job terminar. UI nunca volta para Off entre polls. **CONCLUÍDO 2026-05-12**: `StatusTab::apply_snapshot()` mantém `consecutive_failures_` + `last_known_printing_`. Se query atual falha (code=0 + offline) E último estado conhecido era PRINTING/WARMING (codes 10003/10006) E falhas consecutivas < 3, preserva `LedState::GreenBlink` em vez de descer a Off. Após 3 falhas consecutivas ou retorno legítimo de Off, libera. Fallback prático sem refactor architectural (GUI-LEDS.2 fica como future work). | Média | GUI-LEDS.1 | Média | ✅ Concluído | ✓ |

| | | | | | | | |
| **E21** | **ÉPICO** | **HTTP-USB Bridge REST gateway (inspirado HttpToUsbBridge.exe Brother)** | Média | E9 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 21.0 | Contexto | Aprendido via análise estática (vide `docs/research/win_driver_analysis.md`): Brother distribui `HttpToUsbBridge.exe` no iPrint&Scan. Permite imprimir via HTTP REST sem precisar de driver CUPS instalado. Útil pra clientes remotos (mobile, IoT, headless). Implementação nossa = wrapper sobre nossa pipeline existente. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 21.1 | História | Como dev/ops, quero expor `brhll1222` como API REST para imprimir via curl/POST de qualquer host. | Média | E21 | Média | ✅ Concluído (subitens) | ✓ |
| | | | | | | | |
| 21.1.1 | Tarefa | Criar `src/infra/http/HttpToUsbBridge.{hpp,cpp}` servidor HTTP minimalista (sem deps externas, raw socket TCP + parser stdlib). Endpoints: `POST /print` (raw bytes ou PDF→pdftoraster→rastertobrother), `GET /status` (JSON), `GET /supplies`, `GET /maintenance`. Suporte multipart/form-data + application/pdf. **CONCLUÍDO 2026-05-12 (skeleton)**: C++20 raw socket POSIX, endpoints `GET /health`, `GET /status` (handler injetável), `POST /print` (handler injetável + body bytes). 9 unit tests passando. Multipart/JSON parsing real fica para 21.1.2. | Média | 21.1 | Difícil | ✅ Concluído (skeleton) | ✓ |
| | | | | | | | |
| 21.1.2 | Tarefa | Tests integration: subir bridge em port random + curl POST PDF + esperar 200 + spawn rastertobrother stub para validar pipeline. | Média | 21.1.1 | Média | ✅ Concluído (smoke E2E folha física saiu) | ✓ |
| | | | | | | | |
| 21.1.3 | Tarefa | systemd unit + install.sh: registrar `brhll1222-bridge.service` opt-in (default disabled), port 9100 ou 8631. | Baixa | 21.1.1 | Fácil | ✅ Concluído (bridge_main + .service) | ✓ |
| | | | | | | | |
| **E22** | **ÉPICO** | **EDPK codec — Brother Encrypted Device Package** | Baixa | E19 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 22.0 | Contexto | Spec aprendida via análise estática de `Crypto.dll` + `CryptoUtil.dll` (Brother iPrint&Scan). Documentado em `docs/research/edpk_format.md`. CryptoUtil = OpenSSL 1.0.2s static + AES/MD5/RSA. Magic constants `ekek1` (decrypt) / `ekek3` (re-encrypt). 7 classes C++ Auth*Item. Spec byte-exata da KDF + IV layout requer Ghidra estática (não disponível em pipeline). Skeleton atual no projeto (`src/infra/crypto/BrCryptoPjl.{hpp,cpp}`) tem MD5/AES funcionais; encrypt/decrypt completos retornam `CryptoError::NotImplemented`. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 22.1 | História | Como ops, quero ler/escrever EDPK para backup/restore criptografado de settings (sem firmware OTA — risco brick). | Baixa | E22 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 22.1.1 | Tarefa | Ghidra estática de `CryptoUtil.dll::decryptopjl_ekek1` + `cryptopjl_challenge_ekek3` para extrair KDF, IV layout, padding scheme. Documentar bytes em `docs/research/edpk_format.md` §"Spec byte-exata". | Baixa | 22.0 | Difícil | ✅ Concluído (Ghidra 12.0.4 user-local + pyghidra) | ✓ |
| | | | | | | | |
| 22.1.2 | Tarefa | Implementar `BrCryptoPjl::decrypt_edpk_ekek1` + `reencrypt_edpk_ekek3` completos. TDD com test vectors gerados via Windows VM rodando BRAdmin Pro 4. | Baixa | 22.1.1 | Difícil | ❌ Cancelado | — |
| | | | | | | | |
| 22.1.3 | Tarefa | CLI `brhll1222-edpk` C++20: subcomandos `decrypt`, `encrypt`, `inspect`, `verify`. Flags `--password`, `--model`. | Baixa | 22.1.2 | Média | ❌ Cancelado | — |
| | | | | | | | |
| **E23** | **ÉPICO** | **Query catalog expansion — DINQUIRE/INFO completos** | Média | E14 | Fácil | ✅ Concluído (parcial) | ✓ |
| | | | | | | | |
| 23.0 | Contexto | Aprendido via strings de `BRAppDevKitQuery2.dll` (Brother iPrint&Scan): 31 comandos PJL/Brother úteis catalogados (vide `docs/research/win_driver_analysis.md` §"DINQUIRE catalog"). Inclui `INFO FUNCCAPABILITY`, `INFO BRMAINTENANCE`, `INFO BRMODELINFO`, `DINQUIRE DATETIME`, `NOTIFYBRMAINTENANCE`, etc. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| 23.1 | Tarefa | Expandir `IPrinterStatus` + `BrotherPrinterStatus` com novos métodos: `function_capability()`, `maintenance_info()`, `model_info()`, `device_datetime()`, `enable_maintenance_notifications()`. Structs novas em `PrinterStatus.hpp`: `FunctionCapability`, `MaintenanceInfo`, `ModelInfo`, `DeviceDateTime`. **CONCLUÍDO 2026-05-12**: 4 novos métodos + 4 structs + 6 tests passing. | Média | 23.0 | Fácil | ✅ Concluído | ✓ |
| | | | | | | | |
| 23.2 | Tarefa | Live-test em hardware: rodar `brhll1222-admin` (CLI) com novos comandos + capturar resposta firmware para confirmar field names esperados. Atualizar parser se firmware retornar nomes diferentes do inferido. | Média | 23.1 | Média | ✅ Concluído (live-test HL-L1222: só STATUS responde; firmware entry-level subset reduzido) | ✓ |
| | | | | | | | |
| 23.3 | Tarefa | GUI: aba "Diagnóstico" expandir com `MaintenanceInfo.last_jam_place`, `next_drum_replacement_pages`, `device_datetime` mostrado. | Baixa | 23.1 | Fácil | ✅ Concluído (Capacidades + Manutenção detalhada + Metadata sections) | ✓ |
| | | | | | | | |
| **BUG-MEM** | **ÉPICO** | **Falha de impressão em página densa (anti-trave / backpressure real NÃO integrado ao data path)** | Crítica | E10, E14 | Difícil | ⏳ Pendente | — |
| | | | | | | | |
| MEM.0 | Contexto | **Incidente 2026-06-02**: `/home/petrus/IDrive/Documentos/Docs/CRM.pdf` (1 pág A4, 83 KB, texto/tabela densos, iLovePDF) **falhou** na fila `brhll1222` (pipeline nosso: `pdftoraster → rastertobrother → backend usb`). Desenho simples (só contorno) imprime OK; página densa falha = sintoma clássico de saturação dos **1 MB de RAM** da impressora (vide `docs/HARDWARE_SPEC.md` §35,§184). **Smoking gun**: `UsbFlowController` (E10.1.x) existe mas é **dead code** — só referenciado por si mesmo + `tests/unit/test_flow_controller.cpp`, NUNCA ligado a nenhum caminho de impressão. `rastertobrother.cpp` e `PrintDaemon.cpp` ambos só fazem `fwrite`/`cout.write` sem ler back-channel nem aplicar backpressure. E10.1.2 marcou "✅ Concluído" deferindo a integração com a premissa "downstream pipeline gerencia USB" — premissa **FALSA**: backend CUPS `usb` despeja bytes sem consciência do estado da impressora. Anti-trave nunca foi efetivo no path real. | — | — | — | ⏳ Pendente | — |
| | | | | | | | |
| MEM.0.1 | Contexto | **Hipóteses — VEREDITO PÓS-ONDA 1 (2026-06-02):** **H1 CONFIRMADA (causa raiz):** página densa comprimida ~1,28 MB > 1 MB RAM → firmware `CODE=30016 MEMORY FULL`, ejeta parciais, não imprime. **Driver OFICIAL Brother falha IDÊNTICO no mesmo CRM.pdf** (MEM.1.4) — não é defeito nosso, é limite físico do hardware. **H5 CONFIRMADA (secundária):** `BackchannelReader` busca `/dev/usb/lpN` inexistente (usblp blacklisted) → back-channel nosso é dead code; relevante só pra DETECTAR/reportar o MEMORY FULL, não pra evitá-lo. **H3 REFUTADA:** oficial é fire-and-forget PCL+`ESC*b1030m` (idêntico ao nosso), sem handshake credit-based/band-request; EP IN só carrega USTATUS assíncrono. **Premissa "só HBP nunca PCL" REFUTADA.** **H2 (overrun) improvável** (firmware reporta MEMORY FULL, não overrun). **H4 (Mode9 subótimo) descartada como causa** (nosso output 1,23 MB ≈ oficial 1,29 MB; compressão equivalente). **Implicação:** o fix NÃO é backpressure (não há protocolo de crédito) nem HBP. É reduzir footprint de RAM/página + reportar MEMORY FULL honestamente em vez de silent-discard. | — | — | — | ✅ Concluído | — |
| | | | | | | | |
| MEM.1 | **ONDA 1** | **Diagnóstico / instrumentação (read-only, não-invasivo)**: reproduzir o incidente e confirmar a hipótese antes de qualquer fix. | Crítica | MEM.0 | Média | ✅ Concluído (2026-06-02, 2 sprints: 1.1+1.2+1.3 / 1.4). **Veredito: H1 confirmada (limite físico 1 MB RAM, atinge driver OFICIAL também). H5 confirmada (back-channel nosso é dead code, secundário). H2/H3/H4 refutadas/improváveis.** | ✓ |
| | | | | | | | |
| MEM.1.1 | Tarefa | Reproduzir: `lp -d brhll1222 CRM.pdf` capturando `journalctl`/`/var/log/cups/error_log` (linhas `rastertobrother: page N WxH bpl= lines=`), `dmesg` (USB), e `lpstat`. Registrar mensagem de erro exata. | Crítica | MEM.1 | Fácil | ✅ Concluído (2026-06-02): CUPS reportou `Job completed` para ambos os jobs (CRM denso e hello simples). Filtro `rastertobrother` saiu sem erros. Backend USB enviou 1.234.345 bytes para CRM vs 10.320 bytes para hello. **Zero mensagens de erro no software.** Falha é **silenciosa no hardware**: CRM não saiu fisicamente (confirmado usuário "imprimiu hello"), hello saiu. Classe "filtro aborta em PDF denso" descartada. Falha ocorre na renderização interna da impressora.) | — |
| | | | | | | | |
| MEM.1.2 | Tarefa | Medir volume: rodar o pipeline até `rastertobrother` e medir bytes comprimidos totais do job denso vs job simples. Quantificar razão de compressão e pico de band. Confirmar se excede teto prático do buffer 1 MB. | Crítica | MEM.1 | Média | ✅ Concluído (2026-06-02): Dimensões reais: 4958×7017px, bpl=620, lines=7017. CRM comprimido=1.290.993 B (1,23 MB = 123% do 1 MB RAM) — não cabe se bufferizar página inteira. Hello=10.779 B. Compressão Mode9: CRM=29,7%, Hello=99,8%. Pico band comprimida CRM=38,2 KB; band descomprimida=77,5 KB. Regime streaming band-a-band obrigatório (página inteira overflow garantido). Filter já é streaming (write_all por band de 128 linhas). | — |
| | | | | | | | |
| MEM.1.3 | Tarefa | Capturar back-channel durante o print denso (via `BackchannelReader` standalone ou `brhll1222-admin` em paralelo, ou `usbmon`) para flagrar código BUFFER FULL / BUSY / overrun. Distingue H1 (buffer full) de H2 (overrun) de H3 (espera handshake). | Crítica | MEM.1 | Difícil | 🟡 Parcial (2026-06-02): **H5 CONFIRMADO estruturalmente**: `BackchannelReader` busca `/dev/usb/lpN` (inexistente, usblp blacklisted) — back-channel via nosso código está morto por construção. **H3 forte suporte**: IEEE-1284 verbatim `CMD:PJL,HBP` confirma firmware declara HBP, nunca PCL. PAGECOUNT=8815 (era 7855). Back-channel via libusb direto demonstrou resposta bufferizada/assíncrona: EP 0x82 IN tem lag — watchdog de UsbFlowController precisaria poll iterativo com tolerância a janelas mudas. Captura during-job bloqueada: usbmon requer `sudo modprobe usbmon`; build/ ausente. Discriminante final: MEM.1.4 (baseline oficial + PAGECOUNT antes/após nosso job). | — |
| | | | | | | | |
| MEM.1.4 | Tarefa | Baseline oficial: imprimir o MESMO `CRM.pdf` pela fila `HL-L1222` (driver Brother `brother_lpdwrapper_HLL1222`) e capturar via `usbmon` o tráfego. Comparar com nosso output: presença de handshake HBP / pacing / band-request que nos falta. Decide H3. | Alta | MEM.1 | Difícil | ✅ Concluído (2026-06-02, usbmon3 + tshark): **VEREDITO QUE MUDA O ÉPICO.** Driver OFICIAL Brother (`brother_lpdwrapper_HLL1222`, fila `HL-L1222-SL04` mesmo serial físico bus 003/007) imprimindo o MESMO CRM.pdf **FALHA IDÊNTICO**: `CODE=30016 MEMORY FULL`, ONLINE=FALSE, só ejeta parciais, não imprime o doc. **Não é bug nosso — é limite físico do 1 MB RAM.** Oficial usa `@PJL ENTER LANGUAGE=PCL` + `ESC*b1030m` (idêntico ao nosso). Payload oficial=1.285.646 B vs nosso=1.234.345 B (ambos ~125% da RAM). **H3 REFUTADA**: oficial é fire-and-forget PCL, 157 blocos OUT de 8 KB contínuos sem ACK/credit no EP IN; os 2 IN são USTATUS assíncrono (JOB START + WARMING UP), não flow-control. Premissa "só HBP nunca PCL" REFUTADA. pcaps em /tmp/crm_{official,ours}.pcap + payloads /tmp/{official,ours}_pcl.bin. | ✓ |
| | | | | | | | |
| MEM.1.5 | Tarefa | **EXPERIMENTO H6 (paced-send / FIFO)** — proposto pelo usuário 2026-06-02: mandar CRM.pdf band-a-band com delay + poll de status (USTATUS via libusb EP 0x82) entre bands, dando tempo da engine drenar. **Discrimina H6a (input-FIFO overflow → pacing RESOLVE, mantém 600 dpi full quality) de H6b (engine real-time underrun → pacing NÃO ajuda, papel não pausa mid-página → só downscale resolve)**. Barato, decisivo. Se imprimir fisicamente → FIFO/backpressure é a melhor solução. Se MEMORY FULL de novo → confirma underrun, vai pra downscale. | Crítica | MEM.1 | Média | ✅ Concluído (2026-06-02): **H6b CONFIRMADA, H6a REFUTADA.** 3 tentativas (120ms/band, 400ms/band, sub-chunks 4 KB): TODAS aceitaram o stream comprimido inteiro (1205 KB) **sem MEMORY FULL durante a transferência** — depois estouraram `CODE=30016` **no render/footer (page-eject `\x0C`)**. PAGES=0, PAGECOUNT inalterado (8820→8820), zero folhas. **Gargalo NÃO é FIFO de entrada (engoliu ≥1,18 MB), é RAM de framebuffer de página**: A4 600dpi 1bpp = ~4,15 MiB = 4× o 1 MB RAM, impossível montar independente do ritmo. Pacing é beco sem saída pra 600 dpi. **A4 300dpi = ~1,04 MiB (cabe na fronteira) = único caminho viável.** Impressora se recupera sozinha do MEMORY FULL (não trava). | ✓ |
| | | | | | | | |
| MEM.2 | **ONDA 2** | **DECIDIDA (2026-06-02)**: H6 fechou a investigação. Pacing/FIFO/backpressure REFUTADO (MEM.1.5). Caminho = **(B) downscale 300dpi pra página densa + (C) erro honesto como rede de segurança**. PAGEPROTECT=ON descartado (não há RAM pra proteger página 600dpi). | Crítica | MEM.1 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| MEM.2.1 | Tarefa | Decisão via AskUserQuestion. **RESULTADO**: usuário escolheu testar FIFO 1º (MEM.1.5) → refutou H6a. Restam **(B) Downscale adaptativo**: detectar página densa (volume comprimido > limiar, ex >800 KB) e re-renderizar a 300 dpi (~1,04 MiB, cabe). Único caminho que imprime denso. Trade-off: denso sai em 300 dpi. **(C) Erro honesto**: `BackchannelReader` via libusb EP 0x82, detectar `CODE=30016` e falhar job no CUPS com msg clara (rede de segurança se 300dpi tb estourar). **~~(A) PAGEPROTECT=ON~~ DESCARTADO**: framebuffer 600dpi = 4,15 MiB, sem RAM pra proteger. | Crítica | MEM.2 | Média | ✅ Concluído | ✓ |
| | | | | | | | |
| MEM.3 | **ONDA 3** | **Implementar downscale 300dpi (B) + erro honesto (C)**. Único caminho que imprime denso (H6b: 600dpi impossível em 1 MB). **CTO 2026-06-02: Opção 1 (decimação in-filter no rastertobrother, kernel OR 2x2), detecção por black-ratio pré-encode, ordem SEQUENCIAL com MEM.3.2 (erro honesto) PRIMEIRO como oráculo de validação. Guard `if footprint>teto` preserva path 600dpi byte-exact (golden não regride). TDD obrigatório + fixture densa nova.** | Crítica | MEM.2 | Difícil | ✅ Concluído (MEM.3.1 + MEM.3.2, 174 testes verdes, commits e941c0e + pendente. Falta validação física Onda 5.) | ✓ |
| | | | | | | | |
| MEM.3.1 | Tarefa | **(B) Downscale adaptativo** (PRINCIPAL): em `rastertobrother`, estimar footprint da página; se exceder teto seguro do 1 MB, re-renderizar/reamostrar a 300 dpi antes de codificar (ou sinalizar ao Ghostscript pra rasterizar 300dpi). Validar empiricamente: CRM.pdf imprime físicamente a 300dpi sem MEMORY FULL (verificar via PAGECOUNT++ + folha física). Calibrar limiar. **UX DECIDIDA (usuário 2026-06-02): HÍBRIDO — auto-fallback 600→300dpi quando footprint > teto, MAS logar/notificar o fallback (CUPS log + opcional GUI).** Sempre imprime + transparente. **DECISÕES DE QUALIDADE (usuário 2026-06-02): kernel de decimação = OR 2x2 (qualquer preto → preto; preserva traço fino de texto/tabela). Limiar = AGRESSIVO ~900 KB (footprint estimado > 900 KB → cai 300dpi; maximiza páginas em 600dpi; rede C cobre página-limite que ainda estoure).** **ADR-001 escrito (`docs/adr/ADR-001-downscale-adaptativo-memory-full.md`). ACHADO CRÍTICO: `BrotherBlockEncoder::begin_stream()` tem PCL `\x1B&u600D`/`\x1B*t600R` HARDCODED em 600 (linhas 156-157) enquanto o PJL respeita resolution — fix obrigatório: condicionar ao `config_.resolution` (300→`&u300D`/`*t300R`), preservar bytes 600 exatos (protege golden). Defaults resolvidos: (1) resolução por-JOB único (não mista por-página, simples); (2) polaridade do bit verificar empíricamente contra fixture antes do kernel; (3) estimativa = encode-to-memory medindo bytes reais; (4) notificação GUI = follow-up (CUPS stderr é o mínimo obrigatório).** | Crítica | MEM.3 | Difícil | ✅ Concluído (2026-06-02, TDD, 174 testes verdes verificados, +20): criados `RasterDownscale.{hpp,cpp}` (kernel 2x2 OR puro, 1bpp MSB-first, trata dim ímpar) + `PageDownscaler.{hpp,cpp}` (estimador encode-to-memory + decisão 600/300, sem double-encode no caminho feliz). Fix PCL hardcoded: `BrotherBlockEncoder` condiciona `&u..D`/`*t..R` ao resolution (300→300, 600 byte-exato). `rastertobrother` buffer-then-decide por página, resolução por-job única, log fallback stderr, envs `BR_DOWNSCALE_LIMIT_BYTES`/`BR_DOWNSCALE=off`. **Polaridade confirmada empíricamente: 1=preto → kernel OR** (via hello_raster.bit: 0,74% bits=1 + sentinela 0xFF=linha branca no Mode9). Validado E2E: densa sintética 4,38 MB → 300dpi 872 KB (cabe). **Golden byte-exato preservado** (invariância confirmada unit + E2E). MEM.3.2 intocada. Pendente: validação física (CRM.pdf imprime 300dpi sem MEMORY FULL + polaridade visual). | ✓ |
| | | | | | | | |
| MEM.3.2 | Tarefa | **(C) Erro honesto** (rede de segurança): refatorar `BackchannelReader` pra usar libusb EP 0x82 (não `/dev/usb/lpN`); durante/após job ler USTATUS; ao ver `CODE=30016 MEMORY FULL` reportar falha ao CUPS (exit code) + log claro em vez de silent-discard. | Alta | MEM.3 | Difícil | ✅ Concluído (2026-06-02, TDD, 154 testes verdes verificados): criados `MemoryFullDetector.{hpp,cpp}` (detector stateful, parse PJL + scan cru fail-safe pra frame fragmentado, latch sticky) + `LibusbBackchannel.{hpp,cpp}` (EP 0x82 via **dlopen libusb**, sem dep nova de build/RPM/CI). Filtro usa `cupsBackChannelRead()` (não libusb direto — backend CUPS detém claim durante job) após end_stream, poll 3s configurável `BR_MEMFULL_POLL_SECS`, exit!=0 + `ERROR:` no stderr → CUPS marca job failed. `UsbFlowController`: 30016 reclassificado de pause→ABORT. `BackchannelReader`: enum Transport + fallback opcional, construtor 1-arg default preserva consumidores (admin/GUI/daemon intactos). libusb validado em hardware real (READY/SLEEP lidos). **Pendente validação física do path completo do filtro** (reinstalar rastertobrother + print denso confirma cupsBackChannelRead captura 30016). Decisão dlopen-vs-link aceita (dlopen, reversível, zero dep nova). | ✓ |
| | | | | | | | |
| MEM.3.X | Tarefa | ~~Handshake HBP credit-based / backpressure / FIFO-pacing~~ **CANCELADO (H3 refutada MEM.1.4 + H6a refutada MEM.1.5)**: oficial é fire-and-forget PCL; gargalo é RAM de framebuffer (4,15 MiB vs 1 MB), não fluxo USB. Nem credit-based nem pacing existem/ajudam neste device. Não perseguir. | — | — | — | ❌ Cancelado | — |
| | | | | | | | |
| MEM.4 | **ONDA 4** | **Mitigações de volume** (REFRAME: maioria absorvida pela Onda 2/3 A/B ou descartada pela Onda 1). | Baixa | MEM.1 | Média | ⏳ Pendente | — |
| | | | | | | | |
| MEM.4.1 | Tarefa | ~~`lines_per_band` adaptativo~~ **MOOT (Onda 1)**: pico de band = 38 KB comprimido / 77 KB descomprimido, longe do teto. O estouro é da **página inteira** (1,28 MB), não de band individual. Reduzir band não ajuda. | — | — | — | ❌ Cancelado | — |
| | | | | | | | |
| MEM.4.2 | Tarefa | Fallback de resolução/compressão (300 dpi / ECONOMODE / mode1030 agressivo) — **MOVIDO para MEM.3.2 (opção B)**. Oficial NÃO faz isso (manda 600 dpi e falha), então é diferencial nosso possível. | — | — | — | 📦 Movido p/ MEM.3.2 | — |
| | | | | | | | |
| MEM.4.3 | Tarefa | ~~Auditar eficiência Mode9 vs oficial~~ **DESCARTADO (H4 refutada na MEM.1.4)**: nosso output 1,23 MB ≈ oficial 1,29 MB; compressão equivalente. Não é gargalo. | — | — | — | ❌ Cancelado | — |
| | | | | | | | |
| MEM.5 | **ONDA 5** | **Validação / regressão**. Reusa stress tests já no backlog (E10.1.5, E10.1.6, VAL.2). | Crítica | MEM.3 | Média | 🟡 Parcial (MEM.5.1 ✅ CRM.pdf imprimiu físico 2026-06-02; faltam suite densa estendida MEM.5.2 + regressão MEM.5.3) | ✓ |
| | | | | | | | |
| MEM.5.1 | Tarefa | Re-imprimir `CRM.pdf` + suite de páginas densas (texto cheio, tabelas, imagem raster full-page, halftone denso). Confirmar 100% sucesso físico. | Crítica | MEM.5 | Média | ✅ **VALIDADO FÍSICO (2026-06-02): CRM.pdf IMPRIMIU!** Job 2031 via fila `brhll1222` (filtro novo reinstalado): downscale 600→300dpi disparou automático, backend enviou **503.666 bytes** (vs 1.234.345 B do 600dpi original = 41%, cabe no 1 MB RAM), **zero MEMORY FULL**, job `completed`, folha saiu fisicamente (confirmado pelo usuário). Driver oficial Brother NÃO consegue (trava em 600dpi). Falta estender suite a outras páginas densas (halftone/imagem full-page) + calibrar limiar fino. | ✓ |
| | | | | | | | |
| MEM.5.2 | Tarefa | Executar stress tests deferidos: E10.1.5 (sintético 500 MB) + E10.1.6/VAL.2 (PDF 100 páginas físico, instrumenta `lpstat`+`dmesg`+status PJL). Promover de 📦 VAL-FINAL. | Crítica | MEM.5.1 | Média | 📦 VAL-FINAL (maquina dedicada + tempo; stress automatizado nao testado ainda; MEM.5.1 + unit tests cobrem os casos basicos) | — |
| | | | | | | | |
| MEM.5.3 | Tarefa | Teste de regressao: paginas simples (contorno, grafico VAL.4) continuam OK em 600dpi sem downscale. | Alta | MEM.5.1 | Facil | ✅ Concluido (unit: GoldenSparseRasterStaysAt600ByteExact em test_page_downscaler - hello.ps 11 KB footprint, nao decima, path 600dpi byte-exato preservado. Hardware fisico: job cancelado; firmware HL-L1222 precisa de tempo para voltar a READY apos MEMORY FULL cycle - fallback unit ja cobre a invariancia.) | ✓ |
