#!/bin/bash
# Script de instalação para Fedora (testado em Fedora 43)
#
# Instala:
#   - /usr/local/bin/brhll1222d            (daemon native, modo socket Unix)
#   - /usr/lib/cups/filter/rastertobrother (CUPS filter PWG raster -> PCL Mode 1030)
#   - /usr/share/cups/model/brhll1222.ppd  (PPD apontando ao filter)
#   - /etc/systemd/system/brhll1222d.service
#   - Fila CUPS "brhll1222" via lpadmin (se impressora detectada)
set -e

echo "===> Instalando driver Brother HL-L1222 (Fedora)..."

if ! command -v dnf5 >/dev/null 2>&1; then
    echo "ERRO: dnf5 não encontrado. Este script requer Fedora 39+."
    exit 1
fi

echo "===> Pacotes de build"
sudo dnf5 install -y gcc-c++ cmake ninja-build qt6-qtbase-devel \
    qt6-qtdeclarative-devel gtest-devel gmock-devel \
    cups cups-devel cups-filters

echo "===> Build Release"
mkdir -p build
cmake -S . -B build -GNinja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target driver_daemon rastertobrother brhll1222-admin

echo "===> Instalando binários"
sudo install -m 0755 build/driver_daemon       /usr/local/bin/brhll1222d
sudo install -m 0755 build/rastertobrother     /usr/lib/cups/filter/rastertobrother
sudo install -m 0755 build/brhll1222-admin     /usr/local/bin/brhll1222-admin
# HTTP-USB bridge (E21) - opt-in, não habilita por default.
if [[ -x build/brhll1222-bridge ]]; then
    sudo install -m 0755 build/brhll1222-bridge    /usr/local/bin/brhll1222-bridge
    sudo install -m 0644 scripts/brhll1222-bridge.service /etc/systemd/system/
    echo "  brhll1222-bridge instalado (opt-in: systemctl enable brhll1222-bridge)"
fi
sudo install -m 0644 cupswrapper/brhll1222.ppd /usr/share/cups/model/brhll1222.ppd

echo "===> Systemd unit (instalado mas NÃO habilitado por default)"
sudo install -m 0644 scripts/brhll1222d.service /etc/systemd/system/
# Daemon brhll1222d.service tem Restart=always mas o binário lê stdin
# (modo CUPS filter). Em modo standalone systemd ele sai imediatamente
# e o systemd reinicia em loop infinito (~5 starts/s, log spam no
# journal). Por isso NÃO habilitamos como service por default.
# Pipeline normal de impressão usa o filter rastertobrother invocado
# pelo CUPS, não o daemon standalone.
# Para habilitar manualmente quando o daemon ganhar modo socket-unix
# real (E14.2 push USTATUS):
#   sudo systemctl daemon-reload
#   sudo systemctl enable --now brhll1222d

echo "===> Instalando blacklist usblp (libusb-only architecture)"
# Driver acessa impressora via libusb (CUPS backend usb), nao via /dev/usb/lpN.
# Blacklist usblp evita LIBUSB_ERROR_BUSY por concorrencia com kernel driver.
sudo install -m 0644 scripts/modprobe.d/blacklist-usblp.conf /etc/modprobe.d/blacklist-usblp.conf
# Descarrega usblp se ja estiver carregado (efetiva blacklist sem reboot)
sudo modprobe -r usblp 2>/dev/null || true

echo "===> Instalando udev rule (acesso ao device USB Brother)"
sudo install -m 0644 scripts/udev/99-brother-l1222.rules /etc/udev/rules.d/99-brother-l1222.rules
sudo udevadm control --reload-rules
sudo udevadm trigger --action=add --subsystem-match=usbmisc 2>/dev/null || true
sudo udevadm trigger --action=add --subsystem-match=usb 2>/dev/null || true
# Membership permanente em group lp (efetiva apos relogin). Imune ao
# re-claim do device pelo CUPS backend durante print job (que remove ACL
# uaccess transient).
if ! id -nG "$USER" | grep -qw lp; then
    sudo usermod -aG lp "$USER"
    echo "  AVISO: $USER adicionado ao group lp. LOGOUT + LOGIN para efetivar."
fi

echo "===> Configurando fila CUPS 'brhll1222'"
# Detecta URI USB; se não houver impressora, omite criação de fila
USB_URI=$(lpinfo -v 2>/dev/null | awk '/Brother\/HL-L1222/ {print $2; exit}')
if [[ -n "$USB_URI" ]]; then
    sudo lpadmin -p brhll1222 -E -v "$USB_URI" -P /usr/share/cups/model/brhll1222.ppd
    sudo cupsenable brhll1222 || true
    sudo cupsaccept brhll1222 || true
    echo "Fila criada: brhll1222 -> $USB_URI"
else
    echo "AVISO: nenhuma impressora HL-L1222 detectada via USB."
    echo "Para criar a fila manualmente quando plugar:"
    echo "  sudo lpadmin -p brhll1222 -E -v <uri> -P /usr/share/cups/model/brhll1222.ppd"
fi

echo "===> Instalação concluída."
echo "Imprima com: lp -d brhll1222 arquivo.pdf"
