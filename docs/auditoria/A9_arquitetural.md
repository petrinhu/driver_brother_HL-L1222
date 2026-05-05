# A9 — Análise Arquitetural Geral

> Cross-cutting de A1-A8: pontos onde múltiplas auditorias convergem.

## 1. Padrões positivos identificados

| Padrão | Onde aparece | Auditorias |
|--------|--------------|------------|
| Dependency Inversion (interface no domain) | `IPrinterEncoder` → `BrotherL1222Encoder` | A1, A2 |
| RAII para sockets/fds | `TelemetryServer` ctor/dtor | A4, A5 |
| Smart pointers para ownership | `unique_ptr<IPrinterEncoder>` | A4 |
| Single Responsibility | `CupsGateway` (I/O), `BrotherL1222Encoder` (encoding), `TelemetryServer` (IPC) | A1, A7 |
| Composição sobre herança | `PrintDaemon` compõe encoder + telemetry | A2 |
| Interface library (zero binário no domain) | CMake `Domain INTERFACE` | A2 |

## 2. Padrões negativos / dívida

| Tema | Achados convergentes | Severidade |
|------|----------------------|:----------:|
| **DIP parcial** | A2-06 (PrintDaemon.hpp inclui concrete), A7-01 | 🟠 |
| **Vazamento de implementação POSIX** | A2-08 (TelemetryServer.hpp expõe sockets), A7-02 | 🟠 |
| **Cobertura assimétrica** | A6 (encoder 88% / daemon 0% / cups 0% / telemetry 0%) | 🟠 |
| **Ausência de `[[nodiscard]]`** | A4-05 | 🟠 |
| **Tema visual e i18n** | A3 (sem Breeze, sem tr()) | 🟠 |
| **Threading na UI** | A3 (LogViewerWidget polling síncrono) | 🟠 |
| **Exception swallowing** | A4-07 (`catch(...)` silencioso em PrintDaemon) | 🟠 |

## 3. Gaps de arquitetura

### 3.1 Camada de configuração

Não existe componente dedicado a config (`config/Config.hpp`). Strings como `/tmp/brhll1222.sock`, `saude.json`, `errors.json` estão hardcoded em múltiplos pontos:

| Constante | Locais | Risco |
|-----------|--------|-------|
| `/tmp/brhll1222.sock` | `main.cpp`, `MainWindow.cpp`, `TelemetryServer` ctor | colisão multi-user |
| `saude.json` / `errors.json` | `MainWindow.cpp:18-19`, daemon | trabalho duplicado se mudar path |

**Recomendação:** introduzir `src/infra/config/Config.hpp` (singleton ou injection) com paths derivados de `XDG_RUNTIME_DIR`.

### 3.2 Logging estruturado

`AuditLogger` é função estática que escreve `errors.json` / `saude.json`. Sem rotação, sem nível de log, sem timestamps padronizados.

**Recomendação:** substituir por biblioteca leve (`spdlog`) ou implementar wrapper com níveis (DEBUG/INFO/WARN/ERROR) e rotação automática.

### 3.3 Testabilidade do daemon

`PrintDaemon` recebe `unique_ptr<IPrinterEncoder>` (testável), mas constrói `TelemetryServer` internamente (não injetável). Resulta em 0% de cobertura.

**Recomendação:** refatorar para injetar `ITelemetry` também:

```cpp
class PrintDaemon {
public:
    PrintDaemon(std::unique_ptr<IPrinterEncoder> enc,
                std::unique_ptr<ITelemetry> telem);
};
```

Permite testes com `MockTelemetry` (gmock).

## 4. Conformidade com CONTRACT.md

| Seção CONTRACT.md | Conformidade | Notas |
|-------------------|:------------:|-------|
| §3 SOLID | 🟡 parcial | DIP parcial em PrintDaemon.hpp |
| §4 Patterns | ✅ | Strategy (encoder), Observer (telemetry signals) |
| §5 Architecture Layers | ✅ | Zero violações críticas |
| §6 Clean Code | ✅ | LOC pequeno, funções curtas |
| §8 Security | ✅ | Hardening completo (PIE+RELRO+Canary+NX), zero secrets, CVE-clean |
| §9 Performance | ✅ | Streams chunked (E3.2), zero allocations no hot path do encoder |
| §10 Git | ✅ | Conventional Commits no histórico |
| §11 Testing | 🟡 | Encoder OK; daemon/cups/telemetry sem cobertura |
| §12.1 C++ | 🟡 | `[[nodiscard]]` ausente, rule of 5 incompleto |
| §13 Frameworks (Qt) | 🟡 | Tema Breeze não embarcado, i18n ausente |
| §17 LGPD | n/a | Sem dados pessoais nesse projeto |

## 5. Resultado

Arquitetura sólida com 7 itens de dívida convergentes. Nenhum bloqueador, mas refatoração para 100% de conformidade requer ~1 sprint focado.
