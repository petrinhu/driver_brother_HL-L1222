# Plano de Execução: Sprint 1 — Engenharia Reversa

**Data**: 2026-05-03
**Épico**: E1 — Engenharia Reversa e Pesquisa de Protocolo
**Status**: Planejado
**Referência**: [TODO.md](../../../TODO.md)

## 1. Meta da Sprint
Obter dumps binários consistentes do driver original e mapear a estrutura de comandos PJL e a lógica de compressão RLE específica da Brother HL-L1222.

## 2. Tarefas e Procedimentos

### Tarefa 1.1.1: Captura de Dumps Binários (Print-to-File)
- **Ação**: Configurar o driver original Brother (Perl/RPM) para imprimir em um arquivo binário.
- **Entrada**: Documentos controlados (Página em branco, Página com um "A" centralizado, Página com gradiente).
- **Saída**: Arquivos `data/raw/original_blank.bin`, `data/raw/original_letter_a.bin`.

### Tarefa 1.1.2: Análise Bit-a-bit do Protocolo
- **Ação**: Usar `hexdump` e análise comparativa com o código do `brlaser`.
- **Identificar**:
    - Header PJL (Resolução, Modo Econômico, Densidade).
    - Comandos de início de página e fim de job.
    - Lógica de compressão de linha (Row/Raster data).
- **Documentação**: Salvar em `docs/research/protocol_mapping.md`.

## 3. Estratégia de Teste (Red/Green)
- **Red**: Tentar decodificar o dump original com um parser nulo (deve falhar).
- **Green**: Implementar um "Mock Parser" que consiga identificar corretamente o Header PJL e a resolução configurada no dump.

## 4. Comandos de Execução
```bash
# Criar diretórios de dados
mkdir -p data/raw data/processed docs/research

# Análise inicial de bytes
hexdump -C data/raw/original_letter_a.bin | head -n 50
```

## 5. Critérios de Aceitação (DoD)
- [ ] Pelo menos 3 dumps capturados com resoluções diferentes.
- [ ] Documento `protocol_mapping.md` detalhando os comandos PJL encontrados.
- [ ] Estrutura do raster (bits por pixel, compressão) identificada.
