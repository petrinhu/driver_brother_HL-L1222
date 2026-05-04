# Plano de Execução: Sprint 2 — Camada de Domínio e Encoder

**Data**: 2026-05-03
**Épico**: E2 — Camada de Domínio e Processamento Raster
**Status**: Planejado

## 1. Meta da Sprint
Implementar a interface de domínio `IPrinterEncoder` e o encoder concreto para a Brother HL-L1222, garantindo cobertura de testes via TDD (GTest).

## 2. Tarefas e Procedimentos

### Tarefa 1: Estrutura de Pastas
- Criar: `src/domain/`, `src/infra/`, `src/gui/`, `src/daemon/`, `include/`, `tests/`.

### Tarefa 2: Definição de Interface (DIP)
- Definir `IPrinterEncoder` em `src/domain/interface/`.
- Definir entidades `PrintJob` e `PrinterStatus` em `src/domain/entities/`.

### Tarefa 3: Implementação do Encoder
- Implementar `BrotherL1222Encoder` em `src/infra/encoders/`.
- Utilizar `std::span` e `std::vector<uint8_t>` para processamento eficiente de raster.

### Tarefa 4: Testes Unitários (TDD)
- Criar `tests/unit/test_encoder.cpp`.
- Validar compressão RLE com vetores conhecidos (casos: linha vazia, linha com padrão repetido, linha aleatória).

## 3. Estratégia de Teste (Red/Green/Refactor)
1. **Red**: Criar teste que espera uma saída binária RLE específica para um buffer input.
2. **Green**: Implementar o método `encode_line` minimamente.
3. **Refactor**: Aplicar SOLID e garantir que `IPrinterEncoder` está respeitando o contrato de arquitetura.

## 4. Critérios de Aceitação (DoD)
- [ ] Estrutura de pastas criada.
- [ ] Interface `IPrinterEncoder` aprovada por Auditoria.
- [ ] Encoder implementado com 100% dos testes unitários passando.
- [ ] Cobertura de testes ≥ 80% nos módulos de domínio.
