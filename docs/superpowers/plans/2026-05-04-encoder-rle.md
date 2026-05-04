# Plano de Implementação: BrotherL1222Encoder (Tarefa 2.1.2)

## Objetivo
Implementar a lógica de compressão RLE no `BrotherL1222Encoder` e o empacotamento PJL para a impressora Brother HL-L1222.

## Etapas de Execução

### 1. Pesquisa de Protocolo (Revisão)
- Consultar `docs/research/protocol_mapping.md`.
- Entender a estrutura da trama RLE: [Contador, Dados] ou [Flag, Dados].

### 2. Implementação do Encoder (TDD)
- Criar `tests/unit/test_encoder.cpp` com casos de teste baseados em dumps conhecidos (ex: linha de zeros, linha de alternância).
- Implementar `BrotherL1222Encoder::encode` incrementalmente.

### 3. Integração PJL
- Adicionar os headers PJL necessários antes do stream rasterizado.

## Comandos de Verificação
- `g++ -std=c++20 tests/unit/test_encoder.cpp src/infra/encoders/BrotherL1222Encoder.cpp -lgtest -lgtest_main -o test_encoder`
- `./test_encoder`

---
*Assinado: Gemini CLI / Skill: writing-plans*
