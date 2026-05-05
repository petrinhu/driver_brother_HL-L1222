# Driver Brother HL-L1222 (Native C++20)

![Version](https://img.shields.io/badge/version-v1.0.0-blue)
![License](https://img.shields.io/badge/license-PolyForm--Noncommercial--1.0.0-red)
[![CI](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/driver.yaml/badge.svg?branch=main)](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions)
![C++ Standard](https://img.shields.io/badge/c++-20-brightgreen)

Driver nativo de alta performance para a impressora Brother HL-L1222, escrito em C++20. Projetado para operação em ambientes Linux com integração via CUPS, utilizando compressão RLE nativa e processamento via streams (chunked) para escalabilidade.

## Funcionalidades
- **Core de Compressão:** Algoritmo RLE implementado em C++20 com suporte a PJL headers.
- **Daemon de Impressão:** Processamento eficiente via streaming de dados.
- **Auditoria:** Logs persistentes em formato JSON.
- **Telemetria:** Monitoramento em tempo real via Unix Sockets.
- **GUI:** Interface Qt6 para gerenciamento de fila e logs.

---

## Guia de Instalação

> **⚠️ AVISO DE SEGURANÇA E RESPONSABILIDADE**
> Este procedimento altera configurações do sistema operacional (sistema de impressão CUPS e serviços em background do systemd). 
> 1. Execute apenas em computadores onde você tenha privilégios de administrador.
> 2. Recomendamos fortemente a criação de um "Ponto de Restauração" ou backup do seu sistema antes de prosseguir.
> 3. Se você não se sente confortável usando o terminal, não prossiga.

### Passo 1: Pré-requisitos
*   Sua impressora Brother HL-L1222 conectada via cabo USB.
*   Distribuição Linux baseada em Fedora (suporte a `dnf5` e `systemd`). Testado em Fedora 43.
*   Pacotes de build instalados: `sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel python3 gtest-devel gmock-devel cppcheck clang-tools-extra lcov`.
*   Acesso ao terminal e senha de administrador (sudo).

### Passo 2: Instalação Automática
1.  Abra o seu terminal.
2.  Navegue até a pasta onde baixou os arquivos deste projeto:
    ```bash
    cd caminho/para/a/pasta/do/projeto
    ```
3.  Torne o script de instalação executável:
    ```bash
    chmod +x scripts/install.sh
    ```
4.  Execute o instalador:
    ```bash
    sudo ./scripts/install.sh
    ```
    *O instalador valida `dnf5`, instala dependências (gcc-c++, cmake, ninja-build, qt6-qtbase-devel, gtest-devel, etc.), compila com `cmake --build` (Ninja, Release), instala `driver_daemon` em `/usr/local/bin/brhll1222d` e ativa a unit systemd `brhll1222d`.*

### Passo 3: Adicionar a Impressora no Sistema
1.  Abra o seu navegador de internet e digite na barra de endereços: `http://localhost:631`
2.  Clique na aba **Administração** e depois em **Adicionar Impressora**.
3.  Se solicitado, entre com seu nome de usuário e senha do computador.
4.  Selecione a **Brother HL-L1222 (USB)** na lista de dispositivos.
5.  Em "Modelo", selecione o arquivo PPD fornecido na pasta `exemplos/rpm/cupswrapper/brother-HLL1222-cups-en.ppd`.
6.  Finalize e imprima uma página de teste.

### Solução de Problemas
*   **Impressora não aparece:** Verifique se o cabo USB está bem conectado e ligue/desligue a impressora.
*   **Erro de "Permissão Negada":** Certifique-se de que rodou o comando com `sudo` no Passo 2.
*   **Logs:** Se a impressão falhar, verifique o estado do serviço: `sudo systemctl status brhll1222d`. Logs do daemon: `journalctl -u brhll1222d -f`. Logs auditáveis em `saude.json` e `errors.json` no diretório de trabalho do daemon.

### Como Remover (Desinstalação)
Para remover o driver, execute:
```bash
sudo systemctl disable --now brhll1222d
sudo rm -f /etc/systemd/system/brhll1222d.service
sudo rm -f /usr/local/bin/brhll1222d
sudo rm -f /usr/lib/cups/filter/brhll1222filter
sudo systemctl daemon-reload
```

---

## Licença
Este software está licenciado sob a **PolyForm Noncommercial License 1.0.0**. Consulte o arquivo `LICENSE` para mais detalhes.
