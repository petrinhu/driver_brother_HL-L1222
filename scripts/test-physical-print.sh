#!/usr/bin/env bash
# Smoke test: roda nosso driver_daemon contra raster sintético e envia
# bytes para a impressora física via /dev/usb/lp0. Lê backchannel para
# detectar erros.
#
# Pré-requisitos:
#   - sudo modprobe usblp && sudo chmod 666 /dev/usb/lp0
#   - build/driver_daemon compilado
#   - impressora plugada e ONLINE
#
# Uso:
#   scripts/test-physical-print.sh [raster_size]
set -euo pipefail

REPO="$(dirname "$(realpath "$0")")/.."
DAEMON="$REPO/build/driver_daemon"
LPDEV="/dev/usb/lp0"
SIZE="${1:-200}"

if [[ ! -x "$DAEMON" ]]; then
    echo "ERRO: $DAEMON não encontrado. Build com cmake primeiro." >&2
    exit 1
fi

if [[ ! -w "$LPDEV" ]]; then
    echo "ERRO: $LPDEV sem permissão de escrita. Rode:" >&2
    echo "  sudo modprobe usblp && sudo chmod 666 /dev/usb/lp0" >&2
    exit 1
fi

echo "=== 1. Status pré-teste ==="
python3 "$REPO/scripts/pjl-status.py" --query "INFO STATUS" --timeout 3.0 || true

echo ""
echo "=== 2. Drenando backchannel residual ==="
timeout 1 dd if="$LPDEV" of=/dev/null bs=1 2>/dev/null || true

echo ""
echo "=== 3. Wake-up via @PJL ==="
printf '\x1B%%-12345X@PJL\r\n@PJL ECHO WAKE\r\n\x1B%%-12345X' > "$LPDEV"
sleep 1.5

echo ""
echo "=== 4. Renderizando hello.ps via ghostscript (A4 600dpi mono) ==="
gs -q -dNOPROMPT -dNOPAUSE -dSAFER -sDEVICE=bit -r600 -g4960x7016 \
   -sOutputFile=/tmp/raster_in.bin \
   "$REPO/tests/fixtures/raster/hello.ps" -c quit
ls -la /tmp/raster_in.bin

echo ""
echo "=== 5. Encoder = driver_daemon (BR_LINE_BYTES=620), out = /tmp/raster_out.prn ==="
BR_LINE_BYTES=620 "$DAEMON" < /tmp/raster_in.bin > /tmp/raster_out.prn
ls -la /tmp/raster_out.prn
echo "Header:"
head -c 80 /tmp/raster_out.prn | xxd | head -5
echo "Footer:"
tail -c 16 /tmp/raster_out.prn | xxd

echo ""
echo "=== 6. Enviando para impressora (timeout 10s) ==="
timeout 10 dd if=/tmp/raster_out.prn of="$LPDEV" bs=4096 2>&1 || echo "AVISO: dd timeout ou erro"

sleep 2

echo ""
echo "=== 7. Status pós-teste ==="
python3 "$REPO/scripts/pjl-status.py" --query "INFO STATUS" --timeout 5.0 || true

echo ""
echo "=== 8. Cancelar job pendente ==="
printf '\x1B%%-12345X@PJL\r\n@PJL CANCEL\r\n\x1B%%-12345X' > "$LPDEV"
sleep 1
python3 "$REPO/scripts/pjl-status.py" --query "INFO STATUS" --timeout 3.0 || true

echo ""
echo ">>> Teste concluído. Se a impressora não imprimiu nada e ficou ONLINE,"
echo ">>> o firmware silenciosamente descartou nosso PCL/RLE. Confirma hipótese"
echo ">>> de que LANGUAGE=PCL não é aceito (só HBP+PJL conforme IEEE 1284)."
