#!/usr/bin/env bash
# Teste mínimo de PCL+Mode9: raster 80x100 (small black square stamped no
# top-left). Reduz risco de travar firmware vs full A4.
#
# Uso: scripts/test-minimal-print.sh
set -euo pipefail

REPO="$(dirname "$(realpath "$0")")/.."
DAEMON="$REPO/build/driver_daemon"
LPDEV="/dev/usb/lp0"

if [[ ! -x "$DAEMON" ]]; then
    echo "ERRO: $DAEMON não encontrado." >&2
    exit 1
fi
if [[ ! -w "$LPDEV" ]]; then
    echo "ERRO: $LPDEV sem permissão." >&2
    exit 1
fi

LINES=100
LINE_BYTES=80
TOTAL=$((LINES * LINE_BYTES))

echo "=== Status pré-teste ==="
python3 "$REPO/scripts/pjl-status.py" --query "INFO STATUS" --timeout 4 2>&1 | tail -6

echo ""
echo "=== Wake-up ==="
printf '\x1B%%-12345X@PJL\r\n@PJL ECHO WAKE\r\n\x1B%%-12345X' > "$LPDEV"
sleep 1.5

echo "=== Drain backchannel ==="
timeout 1 dd if="$LPDEV" of=/dev/null bs=1 2>/dev/null || true

echo ""
echo "=== Gerando $TOTAL bytes raster (LINHAS=$LINES x LINE_BYTES=$LINE_BYTES) ==="
# Top 30 linhas brancas, depois 40 linhas com bloco preto na esquerda, depois 30 brancas
python3 - <<PYEOF
out = bytearray()
LINES = $LINES
LINE_BYTES = $LINE_BYTES
for r in range(LINES):
    if 30 <= r < 70:
        # 8 bytes pretos depois brancos
        out.extend(b'\xFF' * 8 + b'\x00' * (LINE_BYTES - 8))
    else:
        out.extend(b'\x00' * LINE_BYTES)
open('/tmp/raster_small.bin', 'wb').write(out)
print(f'wrote {len(out)} bytes')
PYEOF

echo ""
echo "=== Encoding via driver_daemon ==="
BR_LINE_BYTES=$LINE_BYTES "$DAEMON" < /tmp/raster_small.bin > /tmp/raster_small.prn
ls -la /tmp/raster_small.prn
echo "Setup section:"
head -c 128 /tmp/raster_small.prn | xxd | head -8

echo ""
echo "=== Enviando ==="
timeout 5 dd if=/tmp/raster_small.prn of="$LPDEV" bs=4096 2>&1 | tail -3
echo "Sent $(stat -c %s /tmp/raster_small.prn) bytes"

echo ""
echo "=== Aguardando 25s ==="
echo ">>> Observe a impressora: ela DEVE imprimir 1 página com retângulo preto."
