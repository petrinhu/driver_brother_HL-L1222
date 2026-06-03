# Driver Brother HL-L1222 (Native C++20)

[![Version](https://img.shields.io/badge/version-v1.2.1-blue)](https://codeberg.org/petrinhu/driver_brother_HL-L1222/releases/tag/v1.2.1)
![License](https://img.shields.io/badge/license-PolyForm--Noncommercial--1.0.0-red)
[![CI Driver](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/driver.yaml/badge.svg?branch=main)](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/driver.yaml)
[![CI Release](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/release.yaml/badge.svg)](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/release.yaml)
![C++ Standard](https://img.shields.io/badge/c++-20-brightgreen)
![Platform](https://img.shields.io/badge/platform-Linux%20Fedora%2043%2B-orange)
![Tests](https://img.shields.io/badge/tests-174%20passing-success)
[![Codeberg Release](https://img.shields.io/badge/codeberg-release%20v1.2.1-2185D0)](https://codeberg.org/petrinhu/driver_brother_HL-L1222/releases/latest)

Driver nativo de alta performance para a impressora Brother HL-L1222, escrito em C++20. Projetado para operação em ambientes Linux com integração via CUPS, utilizando compressão RLE nativa e processamento via streams (chunked) para escalabilidade.

## ⚠️ Escopo de Compatibilidade

Este driver é **EXCLUSIVO** para o modelo:

- **Brother HL-L1222** (impressora laser monocromática USB-only, VID/PID `04f9:0738`).

**NÃO funciona** em outros modelos Brother (HL-L1212, MFC-*, HL-1200 series legacy, etc.). Cada modelo Brother usa firmware com PJL/PCL diferentes; este driver foi engenheirado-reverso byte-a-byte especificamente contra o firmware da HL-L1222 (`84UN11`). Modelos diferentes precisariam de RE próprio.

Tamanho de papel suportado e validado em hardware: **A4 (210×297 mm)**, 600 dpi monocromático.

O PPD `cupswrapper/brhll1222.ppd` declara também Letter, Legal, Folio, Executive, A5, B5(ISO), B5(JIS) e custom 76-216 mm; estes seguem o spec do hardware mas **não foram validados fisicamente** por indisponibilidade de papel. Veja `TODO.md` item `VAL.4-EXT` para roadmap de validação dos demais tamanhos.

Sem duplex (hardware é simplex puro), sem scanner, sem fax, sem rede (USB-only).

## Funcionalidades
- **Core de Compressão:** Algoritmo RLE implementado em C++20 com suporte a PJL headers.
- **Mode 9 / BrMode1030:** Encoder + decoder delta-row, alternativa ao RLE com redução típica de 15-30% no volume USB.
- **Daemon de Impressão:** Processamento eficiente via streaming de dados.
- **Auditoria:** `StructuredLogger` com timestamp ISO 8601 UTC, JSON escape correto, rotação por tamanho.
- **Telemetria:** Monitoramento em tempo real via Unix Sockets.
- **GUI:** Interface Qt6 para gerenciamento de fila e logs.

---

## Documentação

Hub central; cada documento é autossuficiente.

### Engenharia
- [`CONTRACT.md`](CONTRACT.md): contrato de engenharia (RFC 2119).
- [`TESTES.md`](TESTES.md): procedimentos de teste e auditoria.
- [`AGILE.md`](AGILE.md): metodologia, sprints, DoD.
- [`AUDITORIAS.md`](AUDITORIAS.md): checklists A1 a A10.
- [`DEPLOY_CHECKLIST.md`](DEPLOY_CHECKLIST.md): gating de mudanças irreversíveis.
- [`TODO.md`](TODO.md): backlog (épicos, histórias, tarefas).

### Hardware e protocolo (engenharia reversa)
- [`docs/HARDWARE_SPEC.md`](docs/HARDWARE_SPEC.md): especificações da impressora, comandos PJL Brother BR*, comparativo HL-L1222 vs HL-1222WE.
- [`docs/research/protocol_brother_full.md`](docs/research/protocol_brother_full.md): protocolo Brother completo (60+ comandos PJL, BRCUSTOMMODE/BRCM0001, PML como wrapper SNMP MIB, 200+ enums Brooklyn).
- [`docs/research/mode9_decompiled.md`](docs/research/mode9_decompiled.md): spec byte-exata da compressão PCL Mode 9 (BrMode1030), decompilada de `ADKCore.dll`.
- [`docs/research/mibs/BROTHER-MIB.txt`](docs/research/mibs/BROTHER-MIB.txt): MIB SNMP oficial Brother (1000+ OBJECT-TYPEs).
- [`docs/research/protocol_mapping.md`](docs/research/protocol_mapping.md): mapeamento inicial dos dumps capturados (E1).
- [`docs/research/ghidra/`](docs/research/ghidra/): excerpts de decompilação Ghidra de DLLs nativas Brother.
- [`docs/research/win_driver_analysis.md`](docs/research/win_driver_analysis.md): análise estática do driver Windows oficial Brother (iPrintScan + firmware Y23E), confirmação de `ADKCore.dll`/`Crypto.dll` e correlação com `mode9_decompiled.md`.

### Auditorias (A1 a A10 concluídas)
- [`docs/auditoria/`](docs/auditoria/): relatórios A1 a A10, mais relatório consolidado A10.

---

## Pipeline de impressão

Fluxo end-to-end PDF/PostScript até a impressora (E9):

```
+------+      +----------------+      +---------------+      +-----------------+      +---------+
| User |  ->  | CUPS scheduler |  ->  | pdftoraster   |  ->  | rastertobrother |  ->  |  USB    |
| lp   |      | + PPD          |      | (ghostscript) |      | (filter C++20)  |      | /dev/   |
| GUI  |      | brhll1222.ppd  |      | -> PWG raster |      | PJL+PCL Mode9   |      | usb/lp0 |
+------+      +----------------+      +---------------+      +-----------------+      +---------+
                     ^                                              |
                     |                                              v
              +------+------+                                +--------------+
              | JobConfig:  |                                | HL-L1222     |
              | papel,      |                                | firmware     |
              | resolução,  |                                | renderiza    |
              | mídia,      |                                | + page eject |
              | cópias,     |                                +--------------+
              | economode   |                                       |
              +-------------+                                       v
                                                              +-------------+
                                                              | Backchannel |
                                                              | Bulk IN <-  |
                                                              | PJL status  |
                                                              +-------------+
```

**Componentes**:
- `cupswrapper/brhll1222.ppd`: PPD nativo. Define opções (papel, resolução, mídia, economode) e aponta filter `rastertobrother` em `*cupsFilter`.
- `src/infra/cups/rastertobrother.cpp`: filter C++20 lê PWG raster via `libcupsimage`, popula `JobConfig` das CUPS options, configura `BrotherBlockEncoder` por página, emite stdout PJL+PCL+Mode9.
- `src/infra/encoders/BrotherBlockEncoder`: encoder Brother proprietário (formato decifrado de captura USB oficial). Emite block format `<N>w\x00<L><lines Mode9>` + `1030M\x0C` por página.
- `src/infra/usb/BackchannelReader` + `BrotherPrinterStatus`: lê respostas PJL via Bulk IN para status real-time (CODE/DISPLAY/PAGECOUNT/supplies).

**Anti-trave (E10)**: env `BR_PAGES_PER_JOB=N` faz filter emitir EOJ e reabrir PJL job a cada N páginas, limitando memória da printer em jobs longos.

**Acesso USB (libusb-only)**: o pipeline acessa a impressora exclusivamente via libusb através do CUPS backend `usb`. O módulo kernel `usblp` é colocado em blacklist (`scripts/modprobe.d/blacklist-usblp.conf` instalado em `/etc/modprobe.d/`) para evitar `LIBUSB_ERROR_BUSY` por concorrência entre kernel driver e libusb. Como consequência, `/dev/usb/lp0` não existe no sistema instalado, e ferramentas dev que escrevem direto neste char device requerem `sudo modprobe usblp` ad-hoc. Permissões finais via udev rule `scripts/udev/99-brother-l1222.rules` (MODE 0660 GROUP lp + TAG uaccess) e usuário em group `lp`.

**Imprimir**:
```bash
lp -d brhll1222 documento.pdf                          # default
lp -d brhll1222 -o media=A4 -o Resolution=600dpi doc   # opções PPD
BR_PAGES_PER_JOB=10 lp -d brhll1222 livro_100pgs.pdf   # checkpoint a cada 10
```

---

## Guia de Instalação

> **⚠️ AVISO DE SEGURANÇA E RESPONSABILIDADE**
> Este procedimento altera configurações do sistema operacional (sistema de impressão CUPS e serviços em background do systemd). 
> 1. Execute apenas em computadores onde você tenha privilégios de administrador.
> 2. Recomendamos fortemente a criação de um "Ponto de Restauração" ou backup do seu sistema antes de prosseguir.
> 3. Se você não se sente confortável usando o terminal, não prossiga.

### Passo 1: Pré-requisitos
*   Sua impressora Brother HL-L1222 conectada via cabo USB.
*   Distribuição Linux baseada em Fedora (suporte a `dnf5` e `systemd`). Testado em Fedora 43.
*   Pacotes de build instalados: `sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel gtest-devel gmock-devel cppcheck clang-tools-extra lcov`.
*   Acesso ao terminal e senha de administrador (sudo).

### Passo 2: Instalação Automática
1.  Abra o seu terminal.
2.  Navegue até a pasta onde baixou os arquivos deste projeto:
    ```bash
    cd caminho/para/a/pasta/do/projeto
    ```
3.  Torne o script de instalação executável:
    ```bash
    chmod +x scripts/install.sh
    ```
4.  Execute o instalador:
    ```bash
    sudo ./scripts/install.sh
    ```
    *O instalador valida `dnf5`, instala dependências (gcc-c++, cmake, ninja-build, qt6-qtbase-devel, gtest-devel, etc.), compila com `cmake --build` (Ninja, Release), instala `driver_daemon` em `/usr/local/bin/brhll1222d` e ativa a unit systemd `brhll1222d`.*

### Passo 3: Adicionar a Impressora no Sistema
1.  Abra o seu navegador de internet e digite na barra de endereços: `http://localhost:631`
2.  Clique na aba **Administração** e depois em **Adicionar Impressora**.
3.  Se solicitado, entre com seu nome de usuário e senha do computador.
4.  Selecione a **Brother HL-L1222 (USB)** na lista de dispositivos.
5.  Em "Modelo", selecione o PPD nativo do projeto em `cupswrapper/brhll1222.ppd` (ou `/usr/share/cups/model/brhll1222.ppd` após instalar o RPM).
6.  Finalize e imprima uma página de teste.

### Solução de Problemas
*   **Impressora não aparece:** Verifique se o cabo USB está bem conectado e ligue/desligue a impressora.
*   **Erro de "Permissão Negada":** Certifique-se de que rodou o comando com `sudo` no Passo 2.
*   **Logs:** Se a impressão falhar, verifique o estado do serviço: `sudo systemctl status brhll1222d`. Logs do daemon: `journalctl -u brhll1222d -f`. Logs auditáveis em `saude.json` e `errors.json` no diretório de trabalho do daemon.
*   **Print pelo Brave é flakey (anárquico, ~4-5 de cada 6 prints chegam à impressora):** bug **Brave-specific** confirmado em 2026-05-12; Firefox/Chromium-vanilla/LibreOffice/Okular/`lp` direto no mesmo CUPS imprimem consistente, e reproduz idêntico com driver Brother oficial. Brave também **não enxerga impressoras de rede** no diálogo. Causa provável: stack privacy/security do Brave (Shields, DoH forçado, fingerprint randomization, network isolation do renderer sandbox) interferindo no submit IPP / discovery mDNS. Workarounds: (1) usar **Firefox** para imprimir páginas web direto; (2) no Brave, "Salvar como PDF" → abrir no **Okular** → imprimir; (3) `lp -d brhll1222 arquivo.pdf` direto. Diagnóstico fino documentado em `TODO.md` BUG-BRAVE-PRINT.

### Como Remover (Desinstalação)
Para remover o driver, execute:
```bash
sudo systemctl disable --now brhll1222d
sudo rm -f /etc/systemd/system/brhll1222d.service
sudo rm -f /usr/local/bin/brhll1222d
sudo rm -f /usr/lib/cups/filter/brhll1222filter
sudo systemctl daemon-reload
```

---

## Licença
Este software está licenciado sob a **PolyForm Noncommercial License 1.0.0**. Consulte o arquivo `LICENSE` para mais detalhes.
