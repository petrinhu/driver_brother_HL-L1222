# Design de Arquitetura: Driver Brother HL-L1222 Moderno

**Data**: 2026-05-03
**Status**: DRAFT (Aguardando Aprovação)
**Referências**: [CONTRACT.md](../../CONTRACT.md), [TESTES.md](../../TESTES.md), [AGILE.md](../../AGILE.md)

## 1. Visão Geral
Sistema de driver nativo composto por Filtro Raster (C++20), Daemon de Telemetria e GUI Qt6. Foco em performance, segurança de memória e auditoria detalhada via JSON.

## 2. Arquitetura (SOLID / 4 Camadas)

### 2.1 Camada de Domínio (`src/domain`)
- **`IPrinterEncoder`**: Interface pura para conversão de raster em comandos de impressora.
- **`BrotherL1222Encoder`**: Implementação concreta (Protocolo Brother RLE/PJL).
- **Entidades**: `PrintJob`, `PrinterStatus`.

### 2.2 Camada de Aplicação (`daemon/`)
- **`brhll1222d`**: Daemon centralizador.
- **IPC**: Unix Domain Socket (`/run/brhll1222.sock`).
- **Persistência**: Gravação de `errors.json` e `saude.json` no diretório de dados.

### 2.3 Camada de Apresentação (`gui/`)
- **`brhll1222-manager`**: Qt6 (MVVM).
- **Aba de Auditoria**: Consome histórico JSON e eventos live via Socket.

### 2.4 Camada de Infraestrutura (`src/infra`)
- **`CUPSFilter`**: Wrapper que recebe stdin/stdout do CUPS e orquestra o Encoder.
- **`USBMonitor`**: Implementação de polling PJL via libusb.

## 3. Protocolo de Comunicação (IPC)
- **Formato**: JSON-RPC over Unix Sockets.
- **Eventos**: `JOB_START`, `PAGE_PRINTED`, `ERROR_REPORTED`, `STATUS_UPDATE`.

## 4. Plano de Testes (Conforme TESTES.md)

| ID | Tipo | Descrição |
| :--- | :--- | :--- |
| **T1** | Unitário | Validar `BrotherL1222Encoder` com buffers RLE conhecidos. |
| **T4** | ASan/UBSan | Rodar Filtro e Daemon sob sanitizers para garantir zero leaks. |
| **T14** | Integração | **CUPS Sandbox**: Comparar saída binária do filtro com dump original. |
| **A2** | Auditoria | Validar isolamento das camadas (sem SQL/USB na GUI). |
| **A3** | UX | Validar latência da telemetria (< 200ms via Sockets). |

## 5. Definição de Pronto (DoD)
- [ ] Código em conformidade com C++20 e `CONTRACT.md`.
- [ ] T1 e T14 passando com 100% de sucesso.
- [ ] Zero erros detectados por `style-guard`.
- [ ] Tabela `TODO.md` atualizada com o progresso.

---
**Aprovado por**: (Aguardando usuário)
