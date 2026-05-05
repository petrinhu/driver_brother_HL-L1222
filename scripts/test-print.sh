#!/bin/bash
# scripts/test-print.sh — smoke print via container
#
# Uso:
#   scripts/test-print.sh                       # input fixo (5 × 0xAA)
#   scripts/test-print.sh < arquivo.bin         # input arbitrário do stdin
#   DEVICE=/dev/usb/lp1 scripts/test-print.sh   # device alternativo
#   IMAGE=brhll1222:custom scripts/test-print.sh
#
# Pré-requisitos:
#   - Impressora Brother HL-L1222 plugada via USB.
#   - Módulo usblp carregado (default em Fedora; lsmod | grep usblp).
#   - Usuário no grupo lp (id | grep lp). Se não:
#       sudo usermod -aG lp $USER  e relogar.
#   - Imagem brhll1222 construída: podman build -t brhll1222 .

set -euo pipefail

DEVICE="${DEVICE:-/dev/usb/lp0}"
IMAGE="${IMAGE:-brhll1222}"

if ! lsusb | grep -qi '04f9:'; then
    echo "ERRO: nenhum dispositivo Brother (vendor 04f9) em lsusb." >&2
    echo "Confirme que a impressora está ligada e o cabo USB conectado." >&2
    exit 2
fi

if [[ ! -c "$DEVICE" ]]; then
    echo "ERRO: $DEVICE não existe ou não é character device." >&2
    echo "Verifique: ls /dev/usb/lp*" >&2
    exit 2
fi

if [[ ! -w "$DEVICE" ]]; then
    echo "ERRO: sem permissão de escrita em $DEVICE." >&2
    echo "Adicione seu usuário ao grupo lp:" >&2
    echo "  sudo usermod -aG lp \$USER  e relogue." >&2
    exit 2
fi

if ! podman image exists "$IMAGE"; then
    echo "ERRO: imagem $IMAGE não encontrada." >&2
    echo "Build:  podman build -t brhll1222 ." >&2
    exit 2
fi

run_daemon_to_device() {
    podman run --rm -i \
        --device="$DEVICE" \
        --entrypoint /bin/bash \
        "$IMAGE" \
        -c "/usr/local/bin/brhll1222d > $DEVICE"
}

if [[ -t 0 ]]; then
    echo "→ stdin não fornecido; usando input fixo (5 × 0xAA)" >&2
    printf '\xAA\xAA\xAA\xAA\xAA' | run_daemon_to_device
else
    run_daemon_to_device
fi

echo "OK: bytes enviados a $DEVICE." >&2
