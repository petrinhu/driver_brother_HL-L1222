# Driver Brother HL-L1222 (Native C++20)

![Version](https://img.shields.io/badge/version-v1.0.0-blue)
![License](https://img.shields.io/badge/license-PolyForm--Noncommercial--1.0.0-red)
![Build Status](https://img.shields.io/badge/build-passing-brightgreen)
![C++ Standard](https://img.shields.io/badge/c++-20-brightgreen)

Driver nativo de alta performance para a impressora Brother HL-L1222, escrito em C++20. Projetado para operação em ambientes Linux com integração via CUPS, utilizando compressão RLE nativa e processamento via streams (chunked) para escalabilidade.

## Funcionalidades
- **Core de Compressão:** Algoritmo RLE implementado em C++20 com suporte a PJL headers.
- **Daemon de Impressão:** Processamento eficiente via streaming de dados.
- **Auditoria:** Logs persistentes em formato JSON.
- **Telemetria:** Monitoramento em tempo real via Unix Sockets.
- **GUI:** Interface Qt6 para gerenciamento de fila e logs.

## Licença
Este software está licenciado sob a **PolyForm Noncommercial License 1.0.0**. Consulte o arquivo `LICENSE` para mais detalhes.
