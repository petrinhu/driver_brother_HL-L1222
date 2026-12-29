# AGENTS.md

Instruções para agentes de IA que leem este repositório.

## Quando usar este arquivo

Leia AGENTS.md antes de qualquer tarefa de documentação, wiki, resumo ou análise do repo. Ele define o contexto, os arquivos autoritativos e o que NÃO inferir sem ler.

---

## O que é este projeto

Driver Linux nativo C++20 para a impressora **Brother HL-L1222** (laser monocromática USB, `04f9:0738`). Desenvolvido via engenharia reversa do firmware e driver oficial Windows Brother.

**Escopo estrito**: APENAS HL-L1222 + papel A4. Sem rede, sem duplex, sem scanner.

**Stack**: C++20 | Qt6 | CUPS | libusb | OpenSSL | GTest | Ninja/CMake

**Licenca**: PolyForm Noncommercial License 1.0.0 (nao-comercial, uso pessoal/academico).

---

## Arquivos autoritativos (ler em ordem)

### 1. Visao geral
- `README.md` - visao geral, badges CI/release, sumario de funcionalidades, links.
- `CHANGELOG.md` - historico de versoes (v1.0.0 a v1.2.1+), entradas em pt-br + en.
- `LICENSE` - PolyForm Noncommercial 1.0.0.

### 2. Engenharia
- `CONTRACT.md` - contrato de arquitetura (RFC 2119); regras MAY/MUST/SHALL.
- `TESTES.md` - procedimentos de teste e auditoria.
- `AGILE.md` - metodologia agil, sprints, DoD.
- `CONTRIBUTING.md` - guia de contribuicao.
- `SECURITY.md` - politica de seguranca.
- `docs/adr/ADR-001-downscale-adaptativo-memory-full.md` - decisao arquitetural do downscale adaptativo 600->300 dpi para paginas densas que excedem o 1 MB de RAM do firmware.

### 3. Arquitetura interna
- `docs/claude/architecture.md` - 4 camadas (gui/daemon/domain/infra), regras de fluxo, anti-leaks.
- `docs/claude/build-test.md` - CMake, Ninja, targets, GTest, deps Fedora.
- `docs/claude/install-run.md` - scripts/install.sh, RPM, lp, HTTP bridge, CLIs, IPC.
- `docs/claude/conventions.md` - C++20, TDD, commits conventional, anti-patterns.
- `docs/claude/ci.md` - Forgejo Actions, runner, badges.
- `docs/claude/reference-assets.md` - material RE Brother (removido do repo; apenas referencias historicas).

### 4. Hardware e protocolo
- `docs/HARDWARE_SPEC.md` - especificacoes fisicas HL-L1222, comandos PJL Brother, implicacoes de engenharia (1 MB RAM, USB 2.0 Full-Speed). **Nota**: secao 184 foi corrigida em 2026-06-02 (premissa de backpressure era factualmente errada; ver ADR-001).
- `docs/research/protocol_brother_full.md` - protocolo Brother completo (60+ comandos PJL, BRCM, PML/SNMP).
- `docs/research/mode9_decompiled.md` - spec byte-exata PCL Mode 9 (BrMode1030) decompilada de ADKCore.dll.
- `docs/research/protocol_mapping.md` - mapeamento de dumps USB capturados.
- `docs/research/win_driver_analysis.md` - analise estatica driver Windows Brother; nota historica: pasta exemplos/win/ removida do repo.

### 5. Backlog e estado atual
- `TODO.md` - backlog tabular (epicos, historias, tarefas com status). **Fonte de verdade** do que foi feito e o que falta. Ultimo epico ativo: BUG-MEM (pagina densa + MEMORY FULL, resolvido em 2026-06-02).
- `docs/auditoria/A10_relatorio_final.md` - relatorio consolidado de auditoria (A1-A10).
- `docs/auditoria/A11_dod_release.md` - DoD de release, gaps e decisao GO/NO-GO.

---

## Estrutura de diretorios

```
src/
  gui/          Qt6 MVVM (MainWindow, StatusTab, AdminTab, PressureTab, LogViewerWidget)
  daemon/       PrintDaemon (orchestracao, socket server, USB polling)
  domain/       Interfaces puras + entidades (header-only, zero deps externas)
  infra/
    cups/       rastertobrother (CUPS filter), MemoryFullDetector, CupsGateway
    encoders/   BrotherBlockEncoder, Mode9Codec, RasterDownscale, PageDownscaler
    usb/        BackchannelReader, LibusbBackchannel, BrotherPrinterStatus,
                UsbFlowController, UsbDiscovery
    crypto/     BrCryptoPjl (SHA-256 KDF + AES-256-GCM)
    http/       HttpToUsbBridge
    brcustom/   BrcmPackage
    config/     Config
  cli/          admin_main, bridge_main, edpk_main, usb_decode_main

tests/
  unit/         GTest (contagem atual, depois do build: `ctest --test-dir build -N`)
  fixtures/     golden (hello.prn/hello_raster.bit), usb (brother_official_print.bin)

cupswrapper/    brhll1222.ppd (PPD CUPS customizado)
scripts/        install.sh, brhll1222d.service, udev/99-brother-l1222.rules, modprobe.d/
packaging/      brhll1222.spec (RPM Fedora)
.forgejo/       workflows/driver.yaml, release.yaml (CI/CD Codeberg)
docs/           HARDWARE_SPEC.md, adr/, auditoria/, claude/, research/
```

---

## Contexto tecnico essencial para wiki

### Pipeline de impressao

```
PDF/PS
  -> Ghostscript (gstoraster, pdftopdf)
  -> CUPS PWG raster 1bpp 600dpi
  -> rastertobrother (nosso CUPS filter)
       [buffer-then-decide por pagina]
       [se footprint > ~900 KB: decima 2x2 OR -> 300dpi (auto-fallback)]
       [log stderr se fallback: "fallback 600->300 dpi (pagina densa)"]
  -> BrotherBlockEncoder (PCL Mode 1030 / BrMode1030, delta-row Mode9)
  -> bytes USB via backend CUPS (libusb, blacklist usblp)
  -> firmware Brother HL-L1222
```

### Problema critico resolvido (BUG-MEM, 2026-06-02)

- HL-L1222 tem **1 MB de RAM**. Paginas densas (CRM.pdf, tabelas, texto cheio) = framebuffer A4 600dpi = ~4,15 MiB = overflow garantido = `CODE=30016 MEMORY FULL` no firmware.
- O driver oficial Brother Windows falha **identico** nesse hardware.
- **Nossa solucao**: `PageDownscaler` estima o footprint comprimido (encode-to-memory); se > 900 KB, decima 2x2 OR para 300dpi antes de encodar. Resultado: CRM.pdf = 503 KB (41% do original) = imprime. **Nenhum driver Linux ou Windows faz isso**.
- Deteccao de MEMORY FULL via `cupsBackChannelRead()` + `MemoryFullDetector` (parser PJL + scan cru fail-safe): se o firmware reportar 30016 mesmo a 300dpi (pagina extrema), o job falha com erro claro em vez de silent-discard.

### Arquitetura USB (libusb-only)

- **usblp blacklisted**: o kernel driver `usblp` e bloqueado. `/dev/usb/lp0` nao existe.
- Acesso via libusb direto: `/dev/bus/usb/<bus>/<dev>`, grupo `lp`, sem sudo.
- BackchannelReader: EP 0x82 IN (16B, assincrono/laggy). Query PJL via EP 0x01 OUT.
- Novo `LibusbBackchannel`: dlopen libusb-1.0 (zero dep nova de build/RPM).

### Binarios entregues

| Binario | Funcao |
|:---|:---|
| `rastertobrother` | CUPS filter (core do driver) |
| `brhll1222d` | Daemon de telemetria/status |
| `brhll1222gui` | GUI Qt6 (fila, logs, diagnostico, pressao USB) |
| `brhll1222-admin` | CLI: status, capability, maintenance, model, datetime |
| `brhll1222-bridge` | HTTP-USB bridge REST (POST /print, GET /status) |
| `brhll1222-edpk` | CLI: inspect/verify containers EDPK Brother |

---

## Instrucoes para criar a Wiki no Codeberg

### Objetivo

Criar uma Wiki publica no repo `github.com/petrinhu/driver_brother_HL-L1222` que explique o projeto para **usuarios iniciantes em computacao** - sem assumir conhecimento previo de Linux, CUPS, drivers ou impressoras.

### Estrutura de paginas sugerida

```
Home                       <- pagina inicial (o que e, para quem serve)
Instalacao                 <- passo a passo, Fedora primeiro
  Requisitos               <- hardware (impressora), software (Fedora 43+)
  Instalacao-Rapida        <- RPM release vs build do fonte
  Pos-Instalacao           <- udev, grupo lp, relogin, teste basico
  Solucao-de-Problemas     <- erros comuns
Pipeline-de-Impressao      <- como funciona (nao tecnico primeiro, diagrama depois)
  Como-o-Driver-Funciona   <- PDF -> impressao (linguagem leiga)
  Paginas-Densas           <- downscale automatico (por que imprime a 300dpi?)
  Limitacoes               <- so A4, so HL-L1222, sem duplex
Ferramentas
  brhll1222-admin          <- status, diagnostico, exemplos de uso
  brhll1222-bridge         <- HTTP REST, curl exemplos
  GUI                      <- screenshots, o que cada aba faz
Desenvolvimento
  Build                    <- cmake, ninja, GTest
  Arquitetura              <- 4 camadas, diagrama
  Contribuindo             <- CONTRIBUTING.md resumido
  Protocolo-Brother        <- PJL, Mode9, RE policy (para devs)
Historico
  Versoes                  <- CHANGELOG resumido
  Engenharia-Reversa       <- o que foi descoberto e como
```

### Como criar as paginas (Codeberg API)

O Codeberg Forgejo tem API REST para wiki. Token de autenticacao necessario (env `FORGEJO_TOKEN`):

```bash
# Criar/atualizar pagina de wiki via API:
curl -X POST \
  -H "Authorization: token $FORGEJO_TOKEN" \
  -H "Content-Type: application/json" \
  "https://codeberg.org/api/v1/repos/petrinhu/driver_brother_HL-L1222/wiki/pages" \
  -d '{
    "title": "Home",
    "content_base64": "<BASE64 do conteudo markdown>",
    "message": "criar pagina Home"
  }'

# Para paginas com / no titulo (sub-paginas), use - no lugar:
# titulo "Instalacao/Requisitos" -> "Instalacao-Requisitos" ou criar hierarquia

# Listar paginas existentes:
curl -H "Authorization: token $FORGEJO_TOKEN" \
  "https://codeberg.org/api/v1/repos/petrinhu/driver_brother_HL-L1222/wiki/pages"
```

**Alternativa via git** (mais simples para muitas paginas):

```bash
# O wiki Codeberg e um repo git separado:
git clone https://github.com/petrinhu/driver_brother_HL-L1222.wiki.git
# Criar arquivos .md (um por pagina), commit, push
# Titulo da pagina = nome do arquivo sem .md (espacos -> -)
```

### Estilo de escrita para a wiki

- Explique todo jargao na primeira ocorrencia: "CUPS (sistema de impressao do Linux, equivalente ao spooler do Windows)", etc.
- Passo-a-passo numerado com outputs esperados de cada comando.
- Mensagens de erro comuns e o que fazer.
- Nao assumir que o usuario sabe o que e um terminal, rpm, ou daemon.
- Links internos entre paginas da wiki.
- Linguagem: pt-br, clara, sem giria tecnica sem explicacao.

### O que destacar como diferencial

1. **Downscale automatico**: paginas densas que travam o driver oficial Brother imprimem automaticamente a 300dpi. Zero acao do usuario.
2. **Erro honesto**: se mesmo assim a impressora rejeitar, o erro e claro (nao mais "imprimiu" sem nada sair).
3. **Libusb-only**: sem kernel driver `usblp`, mais estavel.
4. **Open source** (PolyForm-NC): inspecionavel, contribuivel.

### Fontes para cada secao da wiki

| Secao wiki | Fonte no repo |
|:---|:---|
| Home | README.md (intro + escopo) |
| Requisitos | README.md + docs/claude/install-run.md |
| Instalacao | scripts/install.sh + docs/claude/install-run.md |
| Como funciona | docs/claude/architecture.md (adaptado para leigo) |
| Paginas densas | docs/adr/ADR-001-downscale-adaptativo-memory-full.md (secao Contexto) |
| Limitacoes | README.md (secao Escopo de Compatibilidade) |
| brhll1222-admin | src/cli/admin_main.cpp + README.md |
| brhll1222-bridge | src/cli/bridge_main.cpp + README.md |
| GUI | src/gui/ + README.md |
| Build | docs/claude/build-test.md |
| Arquitetura | docs/claude/architecture.md |
| Contribuindo | CONTRIBUTING.md |
| Protocolo | docs/research/protocol_brother_full.md (sumario) |
| Versoes | CHANGELOG.md |
| Engenharia reversa | docs/research/win_driver_analysis.md (resumo etico) |

---

## O que NAO fazer

- Nao commitar binarios Brother no repo (policy RE: docs/claude/reference-assets.md).
- Nao incluir na wiki os bytes/hashes das DLLs Brother (material proprietario).
- Nao afirmar que o driver funciona em outros modelos (so HL-L1222, so A4).
- Nao modificar arquivos canonicos fora do projeto.
- Nao usar em-dash (U+2014) ou en-dash (U+2013) em texto user-facing (hook bloqueador ativo).

---

## Agente recomendado para criar a wiki

`technical-writer` - possui ferramentas de leitura, escrita e busca. Instrua-o a:
1. Ler os arquivos listados em "Fontes para cada secao".
2. Criar os arquivos `.md` clonando `https://github.com/petrinhu/driver_brother_HL-L1222.wiki.git`.
3. Um arquivo por pagina, em pt-br, estilo iniciante.
4. Push para o wiki repo.
