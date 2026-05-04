# TODO.md

## TEMA: Driver Nativo Brother HL-L1222 (C++20 / Qt6)

| ID | Grupo | Descrição Técnica | Prioridade | Pré-requisito | Dificuldade | Status | Estado Auditado |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **E1** | **ÉPICO** | **Engenharia Reversa e Pesquisa de Protocolo** | Crítica | - | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 1.1 | História | Como dev, quero capturar dumps binários (Print-to-File) para ter fonte de verdade. | Alta | - | Fácil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 1.1.1 | Tarefa | Executar análise bit-a-bit dos comandos PJL e RLE no driver original. | Crítica | 1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E2** | **ÉPICO** | **Camada de Domínio e Processamento Raster** | Alta | E1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.1 | História | Como sistema, quero uma abstração de encoder (DIP) para isolar lógica de hardware. | Alta | 2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.1.1 | Tarefa | Definir `IPrinterEncoder` e entidades `PrintJob` (SOLID/CONTRACT.md). | Alta | 1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.1.2 | Tarefa | Implementar `BrotherL1222Encoder` com compressão RLE. | Crítica | 2.1.1, 1.1.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.2 | História | Como QA, quero testes unitários (T1) para garantir integridade do encoder. | Alta | 2.1.2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 2.2.1 | Tarefa | Criar suíte GTest para `BrotherL1222Encoder` vs Mock Data. | Alta | 2.2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E3** | **ÉPICO** | **Camada de Aplicação (Telemetria & Daemon)** | Alta | E2 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.1 | História | Como usuário, quero telemetria real-time (Sockets) sem travar a impressão. | Alta | - | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.1.1 | Tarefa | Implementar `brhll1222d` (Unix Socket Server + Polling USB/PJL). | Alta | 2 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.1.3 | Tarefa | Implementar persistência auditável em `errors.json` e `saude.json`. | Alta | 3.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E3.2** | **Tarefa** | **Refatoração para Processamento via Streams (Escalabilidade)** | Crítica | E3 | Difícil | ⏳ Pendente | 🔍 |
| | | | | | | | |
| 3.2.1 | Tarefa | Refatorar `IPrinterEncoder` para suporte a `process_chunk()`. | Crítica | E3.2 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 3.2.2 | Tarefa | Migrar Daemon para loop de leitura/escrita em buffers pequenos. | Crítica | 3.2.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E4** | **ÉPICO** | **Camada de Apresentação (GUI Qt6)** | Média | E3 | Média | ⏳ Pendente | 🔍 |

| | | | | | | | |
| 4.1 | História | Como usuário, quero uma interface MVVM para gerenciar fila e auditoria. | Média | 2 | Média | ⏳ Pendente | 🔍 |
| | | | | | | | |
| 4.1.1 | Tarefa | Setup Qt6 MainWindow e Conector de Telemetria (Live Events). | Alta | 3.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 4.1.2 | Tarefa | Implementar visualizador amigável de Auditoria (Parse JSON). | Média | 3.1.2 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 4.1.3 | Tarefa | Implementar Fila de Impressão (MVVM). | Média | 4.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| **E5** | **ÉPICO** | **Integração e Qualidade Final** | Crítica | E1, E2, E3 | Difícil | ⏳ Pendente | 🔍 |
| | | | | | | | |
| 5.1 | História | Como engenheiro, quero um Sandbox (T14) para garantir conformidade binária. | Crítica | 2.2.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.1.1 | Tarefa | Implementar script de comparação binária (Filtro vs Dump Original). | Crítica | 5.1 | Difícil | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.2 | História | Como usuário, quero um instalador automatizado com systemd units. | Alta | 5.1.1, 4.1.1 | Média | ✅ Concluído | 🔍 |
| | | | | | | | |
| 5.2.1 | Tarefa | Criar script de deploy e empacotamento. | Alta | 5.2 | Média | ✅ Concluído | 🔍 |
