# A8 — Consistência `.hpp` vs `.cpp`

> Verificação de declarações vs implementações.

## 1. Headers com `.cpp` correspondente

| Header | `.cpp` | Status |
|--------|--------|:------:|
| `src/daemon/PrintDaemon.hpp` | `PrintDaemon.cpp` | ✅ |
| `src/infra/encoders/BrotherL1222Encoder.hpp` | `BrotherL1222Encoder.cpp` | ✅ |
| `src/infra/cups/CupsGateway.hpp` | `CupsGateway.cpp` | ✅ |
| `src/infra/telemetry/TelemetryServer.hpp` | `TelemetryServer.cpp` | ✅ |
| `src/gui/MainWindow.hpp` | `MainWindow.cpp` | ✅ |

## 2. Headers `header-only` (intencional)

| Header | Justificativa |
|--------|---------------|
| `src/domain/interface/IPrinterEncoder.hpp` | Interface abstrata pura (apenas `virtual = 0` + dtor default) |
| `src/domain/entities/PrintJob.hpp` | POD struct + ctor inline trivial |
| `src/infra/debug/AuditLogger.hpp` | Função estática inline curta |
| `src/gui/LogViewerWidget.hpp` | Widget Qt all-inline (12 linhas funcionais) |
| `src/gui/TelemetryClient.hpp` | QObject all-inline (12 linhas) |
| `src/gui/PrintQueueModel.hpp` | QAbstractListModel all-inline |

## 3. Achados

| ID | Severidade | Descrição |
|----|------------|-----------|
| A8-01 | 🟢 | Todos `.cpp` implementam exatamente as funções declaradas no `.hpp` correspondente |
| A8-02 | 🟢 | Zero declarações órfãs (declaração sem definição) |
| A8-03 | 🟢 | Zero definições órfãs (definição sem declaração) |
| A8-04 | 🟠 | Headers Qt all-inline em GUI dificultam separação compilation unit — refatorar quando widgets crescerem (regra de 50 LOC) |
| A8-05 | 🟢 | Match exato de assinaturas (return types, parâmetros, `const`, `override`) |

## 4. Resultado

**Aprovado.** Estrutura `.hpp`/`.cpp` consistente. Headers all-inline são intencionais para classes Qt curtas.
