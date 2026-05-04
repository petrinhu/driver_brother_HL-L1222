# Épico 3: Infraestrutura (CUPS/Daemon)

## Objetivo
Estabelecer a ponte entre o sistema de impressão CUPS e o encoder `BrotherL1222Encoder`, através de um serviço (daemon) capaz de processar os jobs recebidos.

## Sprint Roadmap

1. **3.1.1 - Estrutura do Daemon**
   - Criar `src/daemon/PrintDaemon.hpp` e `.cpp`.
   - Implementar loop de escuta/processamento básico.
   - Teste: verificar instanciamento e inicialização.

2. **3.1.2 - Integração com Interface CUPS**
   - Criar `src/infra/cups/CupsGateway.hpp` e `.cpp`.
   - Implementar leitura de stdin (onde o CUPS envia o job).
   - Teste: simular envio de stream para o daemon.

3. **3.1.3 - Conexão: CUPS -> Daemon -> Encoder**
   - Conectar o fluxo do gateway de impressão com o encoder.
   - Implementar o disparo para saída final (stdout ou porta de impressora).

## Estratégia de Testes
- TDD para cada componente.
- Uso de `std::istringstream` para mockar o fluxo vindo do CUPS.
- Validação de logs via `src/infra/debug` (a criar).

## Dependências
- `BrotherL1222Encoder` (já concluído).
- Bibliotecas do CUPS (a verificar).
