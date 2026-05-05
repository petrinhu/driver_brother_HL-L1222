# A6 — Cobertura de Testes

> Build instrumentado: `cmake -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug`.
> Relatório gerado por: `cmake --build . --target coverage-lcov`.

## 1. Métricas globais

| Métrica | Valor | Target TESTES.md T1 | Status |
|---------|------:|--------------------:|:------:|
| Linhas cobertas | **88.9%** (32 / 36) | ≥ 70% | ✅ |
| Funções cobertas | **83.3%** (5 / 6) | ≥ 70% | ✅ |
| Branches | sem dados | n/a | n/a |

## 2. Cobertura por arquivo

| Arquivo | Linhas hit/total | Funções hit/total |
|---------|-----------------:|------------------:|
| `src/infra/encoders/BrotherL1222Encoder.cpp` | 29 / 33 | 3 / 3 |
| `src/domain/entities/PrintJob.hpp` | 2 / 2 | 1 / 1 |
| `src/domain/interface/IPrinterEncoder.hpp` | 1 / 1 | 1 / 2 |

## 3. Lacunas

| Componente | Cobertura | Razão |
|------------|----------:|-------|
| `PrintDaemon` | 0% | Sem testes unitários — apenas integração via `tests/integration/test_driver_tdd.py` (não instrumentado) |
| `CupsGateway` | 0% | Idem |
| `TelemetryServer` | 0% | Idem |
| `BrotherL1222Encoder` (4 linhas residuais) | 88% | Branches de erro em `wrap_pjl` não exercitadas |

## 4. Gap analysis

Para alcançar 70% global em todo o domínio + infra:

1. Criar `tests/unit/test_print_daemon.cpp` (mock IPrinterEncoder + injeção de socket fake).
2. Criar `tests/unit/test_cups_gateway.cpp` (input via `freopen` redirecionando stdin).
3. Criar `tests/unit/test_telemetry_server.cpp` (já existe `tests/integration/test_telemetry.cpp`, migrar para unit).
4. Adicionar testes para branches de erro (file not open, encoder returning empty).

Estimativa: +200 LOC em testes → cobertura global ~80%.

## 5. Resultado

**Aprovado** para os módulos atualmente testados (encoder + entities). Lacuna: 0% de cobertura em daemon/cups/telemetry — nova história sugerida `E8.1 — Expandir cobertura para 80% global`.
