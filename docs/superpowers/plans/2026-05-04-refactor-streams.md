# Plano de Refatoração: Processamento via Streams (Chunked)

## Objetivo
Migrar a arquitetura de processamento de um modelo "Buffer Total" para "Streaming". Isso permitirá o processamento de jobs de tamanho arbitrário sem esgotar a RAM.

## Mudanças Necessárias

1. **Interface IPrinterEncoder**
   - Adicionar método `process_chunk(const std::vector<uint8_t>& chunk)`.
   - Gerenciar estado interno (ex: bytes pendentes do RLE anterior).

2. **CupsGateway**
   - Mudar de `read_job_data()` para um gerador de chunks ou callback.

3. **Daemon (PrintDaemon)**
   - Implementar `while` loop de leitura:
     ```cpp
     while (gateway.has_data()) {
         auto chunk = gateway.read_next_chunk(CHUNK_SIZE);
         auto encoded = encoder->process_chunk(chunk);
         output.write(encoded);
     }
     ```

## Testes
- Testar buffer parcial (RLE quebra entre chunks).
- Testar performance com stream de 500MB (mock).
- Verificar uso constante de memória (deve ser <= CHUNK_SIZE + overhead).
