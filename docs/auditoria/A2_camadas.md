# A2 — Validação de Arquitetura e Camadas

> Conformidade contra `CONTRACT.md §5` (Architecture Layers) e CLAUDE.md global (4 camadas).
> Critério de aprovação: zero violações 🔴 críticas.

## 1. Regras avaliadas

| Regra | Origem |
|-------|--------|
| Domain MUST NOT importar Qt, CUPS, sockets, SQL, I/O | CONTRACT.md §5.1 |
| Daemon (Application) MAY importar Domain + Infra | CONTRACT.md §5.2 |
| GUI (Presentation) MUST NOT importar Domain/Infra direto — só via socket | CONTRACT.md §5.4 |
| Infra (adapters) MAY importar Domain | CONTRACT.md §5.3 |
| Zero `#include` cruzando camadas inversamente | CONTRACT.md §5.0 |

## 2. Achados

| ID | Severidade | Camada | Descrição | Evidência |
|----|------------|--------|-----------|-----------|
| **A2-01** | 🟢 | Domain | Zero imports de Qt/CUPS/sockets/SQL | `grep -rn "Q[A-Z]\|cups\|sql" src/domain/` → vazio |
| **A2-02** | 🟢 | Domain | Apenas STL no inventário (`<vector>`, `<string>`, `<cstdint>`) | A1_modelagem §4 |
| **A2-03** | 🟢 | Daemon | Dependências corretas (`infra/cups`, `infra/telemetry`, `infra/encoders`, `infra/debug`) | `src/daemon/PrintDaemon.cpp:1-7` |
| **A2-04** | 🟢 | Infra | Encoders/CUPS/Telemetry isolados entre si | grep cruzado vazio |
| **A2-05** | 🟢 | GUI | Não importa Domain nem Infra; comunica via Unix socket apenas | `src/gui/TelemetryClient.hpp` usa `QLocalSocket` |
| **A2-06** | 🟠 | Daemon | `PrintDaemon.hpp` inclui `BrotherL1222Encoder.hpp` (concreto) — DIP parcialmente violado | `src/daemon/PrintDaemon.hpp:4` |
| **A2-07** | 🟢 | Build | Domain é `INTERFACE library` no CMake, garantindo zero binário no domínio | `CMakeLists.txt:16` |
| **A2-08** | 🟠 | Infra/Telemetry | Headers de socket POSIX (`<sys/socket.h>` etc) expostos no header público — vazamento de implementação | `src/infra/telemetry/TelemetryServer.hpp:5-8` |

## 3. Patches sugeridos

### Patch A2-06 — DIP completo no PrintDaemon

```diff
--- a/src/daemon/PrintDaemon.hpp
+++ b/src/daemon/PrintDaemon.hpp
@@ -1,6 +1,6 @@
 #ifndef PRINT_DAEMON_HPP
 #define PRINT_DAEMON_HPP

-#include "../infra/encoders/BrotherL1222Encoder.hpp"
+#include "../domain/interface/IPrinterEncoder.hpp"
 #include "../infra/telemetry/TelemetryServer.hpp"
 #include <memory>
```

Daemon depende apenas da interface; encoder concreto é injetado em `src/main.cpp`.

### Patch A2-08 — Pimpl em TelemetryServer

Mover `<sys/socket.h>`, `<sys/un.h>`, `<unistd.h>`, `<thread>` para o `.cpp`.
Esconder `server_fd_`, `last_client_`, `running_` atrás de `std::unique_ptr<Impl>`.

## 4. Resultado

| Métrica | Valor |
|---------|-------|
| Violações 🔴 críticas | **0** |
| Violações 🟠 importantes | 2 (A2-06, A2-08) |
| Violações 🟢 cosméticas | 0 |

**Aprovado** com 2 ressalvas de design (não bloqueiam build/runtime).
