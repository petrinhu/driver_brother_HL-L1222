#!/bin/bash
# Script de instalação simplificado
set -e

echo "Instalando driver Brother HL-L1222..."

# Compilar
mkdir -p build && cd build
cmake .. && make

# Instalar binários
sudo cp driver_daemon /usr/local/bin/brhll1222d

# Configurar systemd
sudo cp ../scripts/brhll1222d.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable brhll1222d
sudo systemctl start brhll1222d

echo "Instalação concluída com sucesso!"
