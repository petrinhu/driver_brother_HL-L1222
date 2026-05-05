#!/bin/bash
# Script de instalação para Fedora (testado em Fedora 43)
set -e

echo "Instalando driver Brother HL-L1222 (Fedora)..."

# Pacotes de build (idempotente — dnf5 só baixa o que falta)
if ! command -v dnf5 >/dev/null 2>&1; then
    echo "ERRO: dnf5 não encontrado. Este script requer Fedora 39+."
    exit 1
fi
sudo dnf5 install -y gcc-c++ cmake ninja-build qt6-qtbase-devel \
    qt6-qtdeclarative-devel python3 gtest-devel gmock-devel cups

# Compilar (Ninja Release)
mkdir -p build
cmake -S . -B build -GNinja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Instalar binários
sudo install -m 0755 build/driver_daemon /usr/local/bin/brhll1222d

# Configurar systemd
sudo install -m 0644 scripts/brhll1222d.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now brhll1222d

echo "Instalação concluída com sucesso!"
