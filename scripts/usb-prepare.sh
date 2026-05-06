#!/usr/bin/env bash
# Prepara máquina para testes USB com a Brother HL-L1222 plugada.
#
#   sudo scripts/usb-prepare.sh
#
# Faz:
#   - modprobe usblp     -> cria /dev/usb/lp0 (printer character device)
#   - modprobe usbmon    -> habilita /dev/usbmon0..N para tcpdump
#   - chgrp lp + chmod 660 em /dev/usb/lp0 (acesso para grupo lp)
#   - garante que $SUDO_USER está em wheel/lp para acessar a impressora
#     sem sudo a partir de agora.
#
# Idempotente: pode rodar várias vezes.
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "ERRO: precisa rodar com sudo." >&2
    exit 1
fi

VID="04f9"
PID="0738"

echo ">>> Carregando módulos kernel"
modprobe usblp || echo "AVISO: modprobe usblp falhou"
modprobe usbmon || echo "AVISO: modprobe usbmon falhou"

# Aguarda o udev criar /dev/usb/lpN
for i in 1 2 3 4 5; do
    if ls /dev/usb/lp* >/dev/null 2>&1; then break; fi
    sleep 0.2
done

if ! lsusb -d "${VID}:${PID}" >/dev/null 2>&1; then
    echo "AVISO: Brother L1222 (${VID}:${PID}) não detectada no barramento." >&2
fi

if ls /dev/usb/lp* >/dev/null 2>&1; then
    for d in /dev/usb/lp*; do
        chgrp lp "$d" || true
        chmod 660 "$d" || true
        echo "  $d -> $(stat -c '%a %U:%G' "$d")"
    done
else
    echo "AVISO: nenhum /dev/usb/lpN criado. usblp talvez não suporte; modo bidirecional via libusb pode ser necessário." >&2
fi

# Garante membro de grupo 'lp' para o usuário não-root
if [[ -n "${SUDO_USER:-}" ]]; then
    if ! id -nG "${SUDO_USER}" | tr ' ' '\n' | grep -qx lp; then
        echo ">>> Adicionando ${SUDO_USER} ao grupo lp (efeito após relogin)"
        usermod -aG lp "${SUDO_USER}"
    fi
fi

echo ">>> Pronto."
