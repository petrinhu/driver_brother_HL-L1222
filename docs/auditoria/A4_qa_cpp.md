# A4 — QA Geral C++

> Auditoria conforme `AUDITORIAS.md §I4` (C++23 Moderno) e `CONTRACT.md §12.1`.
> Critério: RAII, smart pointers, `[[nodiscard]]`, const correctness, rule of 5/0.

## 1. Achados

| ID | Severidade | Categoria | Descrição | Evidência |
|----|------------|-----------|-----------|-----------|
| A4-01 | 🟢 | Smart pointers | `std::unique_ptr` usado para ownership do encoder | `src/main.cpp:6`, `PrintDaemon.hpp:14` |
| A4-02 | 🟢 | Move semantics | `std::move` em transferência de ownership | `main.cpp:7`, `PrintJob.hpp:14`, `PrintDaemon.cpp:9` |
| A4-03 | 🟢 | Virtual destructor | Presente em `IPrinterEncoder` (interface polimórfica) | `IPrinterEncoder.hpp:9` |
| A4-04 | 🟢 | RAII em sockets | `~TelemetryServer` fecha fds e remove socket file | `TelemetryServer.cpp:33-38` |
| A4-05 | 🟠 | `[[nodiscard]]` | **Zero ocorrências** no codebase. Métodos como `encode()`, `process_chunk()`, `read_next_chunk()` retornam `vector<uint8_t>` que se ignorado vaza work | grep `nodiscard` → vazio |
| A4-06 | 🟠 | Rule of 5/0 | `TelemetryServer` define dtor mas não copy/move ctors → cppcoreguidelines warning | clang-tidy `cppcoreguidelines-special-member-functions` |
| A4-07 | 🟠 | Exception safety | Único `catch(...)` em `PrintDaemon.cpp:30` engole tudo silenciosamente | `PrintDaemon.cpp:30` |
| A4-08 | 🟢 | Member init | `PrintDaemon` e `PrintJob` usam initializer list | OK |
| A4-09 | 🟠 | Default member init | `TelemetryServer` membros inicializados no corpo do ctor em vez de default member init | clang-tidy `modernize-use-default-member-init` |
| A4-10 | 🟢 | `explicit` constructors | Aplicado em `PrintDaemon`, `TelemetryServer` (após patch nesta auditoria) | confirmado |
| A4-11 | 🟢 | C-style cast | Removido em `TelemetryServer.cpp` (substituído por `reinterpret_cast`) | A2 corrigiu |
| A4-12 | 🟠 | `noexcept` em dtors | `~TelemetryServer()` não declarado `noexcept` (default é noexcept mas explicitação é melhor prática) | `TelemetryServer.hpp:13` |
| A4-13 | 🟢 | `auto` para tipos longos | Usado em `main.cpp` apropriadamente | OK |
| A4-14 | 🟠 | `const` correctness | `TelemetryServer::broadcast` poderia ser `const` (não modifica estado próprio, só envia para socket) | clang-tidy `readability-make-member-function-const` |
| A4-15 | 🟢 | Memory leaks | ASan + libFuzzer (296k iterações) não detectaram leaks | E6.3, E6.4 |

## 2. Patches sugeridos

### Patch A4-05 — `[[nodiscard]]` em retornos relevantes

```diff
--- a/src/domain/interface/IPrinterEncoder.hpp
+++ b/src/domain/interface/IPrinterEncoder.hpp
 class IPrinterEncoder {
 public:
     virtual ~IPrinterEncoder() = default;
-    virtual std::vector<uint8_t> encode(const PrintJob& job) = 0;
-    virtual std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) = 0;
+    [[nodiscard]] virtual std::vector<uint8_t> encode(const PrintJob& job) = 0;
+    [[nodiscard]] virtual std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) = 0;
 };
```

Aplicar também em `BrotherL1222Encoder`, `CupsGateway::read_next_chunk`.

### Patch A4-06 — Rule of 5 em TelemetryServer

```cpp
class TelemetryServer {
public:
    explicit TelemetryServer(const std::string& socket_path);
    ~TelemetryServer();

    TelemetryServer(const TelemetryServer&) = delete;
    TelemetryServer& operator=(const TelemetryServer&) = delete;
    TelemetryServer(TelemetryServer&&) = delete;
    TelemetryServer& operator=(TelemetryServer&&) = delete;
    ...
};
```

Sockets/fds não são triviamente copiáveis.

### Patch A4-07 — Logging no catch

```diff
-    } catch (...) {
+    } catch (const std::exception& e) {
+        AuditLogger::log("errors.json", std::string("daemon exception: ") + e.what());
+    } catch (...) {
+        AuditLogger::log("errors.json", "daemon unknown exception");
+    }
```

### Patch A4-09 — Default member init

```cpp
private:
    std::string path_;
    int server_fd_{-1};
    int last_client_{-1};
    bool running_{false};
```

Construtor fica mais simples e zero risco de campo não-inicializado.

### Patch A4-12 — `noexcept` explícito

```diff
-    ~TelemetryServer();
+    ~TelemetryServer() noexcept;
```

E na implementação: `TelemetryServer::~TelemetryServer() noexcept { ... }`.

### Patch A4-14 — `const` em `broadcast`

```diff
-void TelemetryServer::broadcast(const std::string& message) {
+void TelemetryServer::broadcast(const std::string& message) const {
```

(Requer mover `last_client_` para `mutable` ou refatorar.)

## 3. Resultado

| Métrica | Valor |
|---------|-------|
| Achados 🔴 críticos | **0** |
| Achados 🟠 importantes | 6 |
| Achados 🟢 OK | 9 |

**Aprovado** com 6 ressalvas de modernização (não bloqueiam build/runtime).
