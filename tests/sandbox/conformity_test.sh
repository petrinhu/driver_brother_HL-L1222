#!/usr/bin/env bash
# Sandbox de conformidade binária: original.bin -> driver_daemon -> cmp.
# Conformity binária: original.bin -> driver_daemon -> cmp.
set -euo pipefail

DAEMON="${DRIVER_DAEMON_BIN:-./build/driver_daemon}"
ORIGINAL="data/raw/captured/original.bin"

if [[ ! -f "$ORIGINAL" ]]; then
    echo "AVISO: $ORIGINAL não encontrado; pulando sandbox."
    exit 0
fi

OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT

"$DAEMON" < "$ORIGINAL" > "$OUT"

if cmp -s "$ORIGINAL" "$OUT"; then
    echo "CONFORMIDADE ATINGIDA: output do driver idêntico ao original."
    exit 0
fi
echo "FALHA: divergência binária detectada." >&2
cmp -l "$ORIGINAL" "$OUT" | head -5 >&2
exit 1
