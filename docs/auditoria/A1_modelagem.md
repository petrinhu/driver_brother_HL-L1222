# A1 — Descoberta e Modelagem

> Auditoria conforme `AUDITORIAS.md` Parte I, seção I2 (Arquitetura 4 Camadas).
> Data: 2026-05-04 · Branch: `main` · LOC src: 452 · LOC tests: 203

## 1. Identificação do projeto

| Campo | Valor |
|-------|-------|
| Nome | Driver Brother HL-L1222 |
| Stack | C++20, Qt6 (GUI), CMake, GTest, libFuzzer |
| Domínio | Driver de impressão Linux (CUPS filter + daemon) |
| Repositório | `codeberg.org/petrinhu/driver_brother_HL-L1222` |
| License | PolyForm-Noncommercial-1.0.0 |

## 2. Inventário de arquivos por camada

| Camada | Diretório | `.hpp` | `.cpp` |
|--------|-----------|-------:|-------:|
| Domain | `src/domain/` | 2 | 0 |
| Application (Daemon) | `src/daemon/` | 1 | 1 |
| Infra — Encoders | `src/infra/encoders/` | 1 | 1 |
| Infra — CUPS | `src/infra/cups/` | 1 | 1 |
| Infra — Telemetry | `src/infra/telemetry/` | 1 | 1 |
| Presentation (GUI) | `src/gui/` | 4 | 2 |
| **Total src** | | **10** | **6** |

## 3. Diagrama de dependências (camadas)

```
┌─────────────────────────────────────────────────────────┐
│  Presentation (GUI Qt6)                                  │
│  src/gui/{MainWindow, TelemetryClient, PrintQueueModel,  │
│           LogViewerWidget}                               │
└────────────────┬────────────────────────────────────────┘
                 │ socket (Unix /tmp/brhll1222.sock)
                 ▼
┌─────────────────────────────────────────────────────────┐
│  Application — Daemon (orquestração)                     │
│  src/daemon/PrintDaemon, src/main.cpp                    │
└──┬─────────────────────┬──────────────────────┬─────────┘
   │                     │                      │
   ▼                     ▼                      ▼
┌──────────┐  ┌──────────────────┐  ┌──────────────────────┐
│ Domain   │  │ Infra            │  │ Infra                │
│ (puro)   │  │ Encoders + CUPS  │  │ Telemetry (sockets)  │
│          │  │                  │  │                      │
│ IPrinter │  │ BrotherL1222     │  │ TelemetryServer      │
│ Encoder  │  │ Encoder          │  │ (Unix domain socket) │
│ PrintJob │  │ CupsGateway      │  │                      │
└──────────┘  └──────────────────┘  └──────────────────────┘
```

Dependências unidirecionais (cada camada depende apenas das de baixo):
- GUI → Daemon (via socket apenas, sem link direto)
- Daemon → Domain + Infra
- Infra → Domain
- Domain → STL apenas

## 4. Inventário de includes do Domain

| Header | Includes |
|--------|----------|
| `src/domain/entities/PrintJob.hpp` | `<vector>`, `<string>`, `<cstdint>` |
| `src/domain/interface/IPrinterEncoder.hpp` | `entities/PrintJob.hpp`, `<vector>` |

**Veredito:** domain puro — zero dependências de Qt, CUPS, sockets, SQL ou I/O.

## 5. Pontos de entrada e saída

| Componente | Tipo | Entrada | Saída |
|------------|------|---------|-------|
| `driver_daemon` | binário | CUPS filter pipe (stdin) | impressora USB + telemetria |
| `brhll1222gui` | binário Qt6 | telemetria socket | UI Qt (fila + logs) |
| `test_encoder` | GTest | mock data | stdout |
| `encoder_fuzz` | libFuzzer | corpus aleatório | stdout |

## 6. Riscos arquiteturais identificados (preliminar)

| ID | Severidade | Descrição |
|----|------------|-----------|
| AR-01 | 🟢 | Daemon e infra fortemente acoplados via include path (`../infra/...`). Funcional, mas dificulta swap de implementação. |
| AR-02 | 🟢 | `PrintDaemon.hpp` inclui `BrotherL1222Encoder.hpp` (concrete) em vez de só `IPrinterEncoder.hpp` (DIP relaxado). |
| AR-03 | 🟢 | GUI sem tema Breeze embarcado conforme preferência universal CLAUDE.md global (item de pendência). |

> Achados detalhados em `A2_camadas.md`, `A4_qa_cpp.md`, `A7_acoplamento.md`.
