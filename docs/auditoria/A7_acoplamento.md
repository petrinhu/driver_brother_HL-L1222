# A7 — Dependências e Acoplamento

> Análise de includes e fan-in/fan-out por componente.

## 1. Inventário de includes únicos

Total de diretivas `#include` distintas no codebase: **47**

### Por categoria

| Categoria | Headers únicos |
|-----------|---------------:|
| STL | ~15 (`<vector>`, `<string>`, `<memory>`, `<thread>`, `<optional>`, `<iostream>`, `<cstring>`, `<cstdint>`, etc.) |
| POSIX/sys | ~6 (`<sys/socket.h>`, `<sys/un.h>`, `<sys/time.h>`, `<unistd.h>`, etc.) |
| Qt6 | ~12 (`<QApplication>`, `<QMainWindow>`, `<QListView>`, `<QTabWidget>`, `<QStatusBar>`, `<QObject>`, `<QLocalSocket>`, `<QString>`, `<QFile>`, `<QTextStream>`, `<QTimer>`, `<QTextEdit>`, `<QVBoxLayout>`, `<QWidget>`, `<QAbstractListModel>`) |
| Internos | ~14 (cross-layer relativos) |

## 2. Acoplamento por arquivo (fan-out)

| Arquivo | Includes externos | Includes internos | Severidade |
|---------|------------------:|------------------:|:----------:|
| `src/main.cpp` | 1 (`<memory>`) | 2 (`PrintDaemon`, `BrotherL1222Encoder`) | 🟢 |
| `src/daemon/PrintDaemon.hpp` | 1 (`<memory>`) | 2 (encoder concreto, telemetry) | 🟠 — DIP |
| `src/daemon/PrintDaemon.cpp` | 1 (`<iostream>`) | 5 (cups, debug, telemetry, encoders, domain) | 🟢 — orquestrador |
| `src/infra/encoders/BrotherL1222Encoder.hpp` | 3 (STL) | 1 (interface) | 🟢 |
| `src/infra/telemetry/TelemetryServer.hpp` | 5 (POSIX + thread) | 0 | 🟠 — vazamento POSIX |
| `src/gui/MainWindow.cpp` | 5 (Qt) | 4 (widgets locais) | 🟢 |

## 3. Fan-in (quem importa cada componente)

| Componente | Importado por |
|------------|--------------|
| `IPrinterEncoder` | encoder concreto, daemon | 2 |
| `PrintJob` | encoder concreto, interface | 2 |
| `BrotherL1222Encoder` | main, daemon (DIP fail), test_encoder, encoder_fuzz | 4 |
| `CupsGateway` | daemon | 1 |
| `TelemetryServer` | daemon | 1 |
| `MainWindow` | main GUI | 1 |
| `LogViewerWidget` | MainWindow | 1 |
| `TelemetryClient` | MainWindow | 1 |
| `PrintQueueModel` | MainWindow | 1 |

## 4. Ciclos de dependência

Análise manual: **zero ciclos**. Grafo é DAG (Directed Acyclic Graph).

```
main → PrintDaemon → IPrinterEncoder ← BrotherL1222Encoder
                  → TelemetryServer
                  → CupsGateway
                  → AuditLogger
GUI → MainWindow → {LogViewerWidget, PrintQueueModel, TelemetryClient}
test_encoder → BrotherL1222Encoder → IPrinterEncoder ← PrintJob
encoder_fuzz → BrotherL1222Encoder
```

## 5. Recomendações

| ID | Severidade | Ação |
|----|------------|------|
| A7-01 | 🟠 | `PrintDaemon.hpp` deve incluir apenas `IPrinterEncoder.hpp` (vide A2-06) |
| A7-02 | 🟠 | `TelemetryServer.hpp` esconder POSIX via PIMPL (vide A2-08) |
| A7-03 | 🟢 | Considerar usar `cpp-dependencies` para grafo automatizado e detecção de futuros ciclos |

## 6. Resultado

| Métrica | Valor |
|---------|-------|
| Ciclos | **0** |
| Módulos com fan-out > 5 | 1 (PrintDaemon.cpp — orquestrador) |
| Vazamentos cross-layer | 0 críticos |

**Aprovado** com 2 ressalvas de design.
