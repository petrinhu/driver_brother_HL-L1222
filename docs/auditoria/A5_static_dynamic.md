# A5 — Análise Estática + Dinâmica Consolidada

> Combina cppcheck (T2), clang-tidy (T2), ASan/UBSan (T4), libFuzzer (T3).

## 1. Análise Estática

| Ferramenta | Status | Achados | Severidade max |
|------------|--------|---------|----------------|
| `cppcheck --enable=warning,performance,portability` | ✅ exit 0 | 0 | n/a |
| `clang-tidy` (config `.clang-tidy`) | ⚠ report-only | 33 warnings | 🟠 |

### Top warnings clang-tidy (agrupados)

| Categoria | Contagem | Exemplo |
|-----------|---------:|---------|
| `readability-braces-around-statements` | ~10 | `if (x) return;` em `TelemetryServer.cpp` |
| `cppcoreguidelines-pro-type-member-init` | 3 | structs POSIX (`sockaddr_un`, `timeval`) sem init |
| `cppcoreguidelines-special-member-functions` | 1 | `TelemetryServer` rule of 5 |
| `modernize-use-default-member-init` | 3 | `server_fd_`, `last_client_`, `running_` |
| `readability-make-member-function-const` | 1 | `broadcast` |
| `cppcoreguidelines-prefer-member-initializer` | 1 | `server_fd_` no ctor body |

Patches consolidados em A4_qa_cpp.md.

## 2. Análise Dinâmica

| Ferramenta | Configuração | Resultado |
|------------|--------------|-----------|
| ASan (`-fsanitize=address`) | test_encoder | **0 leaks, 0 use-after-free, 0 heap-buffer-overflow** |
| UBSan (`-fsanitize=undefined`) | test_encoder | **0 UB detectado** |
| libFuzzer | encoder_fuzz, 296k iterações em 15s | **0 crashes, 0 timeouts** |

### Cobertura do fuzzer

```
cov: 165 ft: 606 corp: 70/6910b lim: 2490 exec/s: 18533 rss: 943Mb
```

165 edges cobertas, 606 features, corpus de 70 inputs (6.9 KB total).
Recommended dictionary: `\x00\x00\x00\x00`, `\x01\x00\x00\x00`, etc. — ASCII boundaries do RLE.

## 3. Resultado consolidado

| Métrica | Valor |
|---------|-------|
| Achados 🔴 estáticos | 0 |
| Achados 🟠 estáticos | 6 (todos em A4) |
| Achados dinâmicos | 0 |

**Aprovado.** Nenhum bug de segurança/memória detectado por ferramentas dinâmicas.
