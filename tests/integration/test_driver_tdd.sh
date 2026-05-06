#!/usr/bin/env bash
# Integration test: driver_daemon stdin -> stdout pipeline.
#
# Verifica framing Brother proprietário: PJL header + PCL setup com
# *b1030m + block <N>w\x00<L>... + 1030M\x0C + EOJ + UEL.
#
# Substitui tests/integration/test_driver_tdd.py (Python eliminado do
# projeto - C++/bash only).
set -euo pipefail

DAEMON="${DRIVER_DAEMON_BIN:-./build/driver_daemon}"
LINE_BYTES="${BR_LINE_BYTES:-8}"
INPUT="$(mktemp)"
OUTPUT="$(mktemp)"
trap 'rm -f "$INPUT" "$OUTPUT"' EXIT

# Input: 2 bands completos = LINE_BYTES * 256 zeros.
head -c "$((LINE_BYTES * 256))" /dev/zero > "$INPUT"

BR_LINE_BYTES="$LINE_BYTES" "$DAEMON" < "$INPUT" > "$OUTPUT"
SIZE=$(stat -c %s "$OUTPUT")

# Asserções (grep -P para regex perl-style com bytes).
fail=0
check() {
    local needle="$1"
    local desc="$2"
    if grep -qP --binary-files=text "$needle" "$OUTPUT"; then
        : # OK
    else
        echo "FAIL: $desc (needle=$needle)" >&2
        fail=1
    fi
}

# UEL inicial.
if ! head -c 9 "$OUTPUT" | grep -qF $'\x1B%-12345X'; then
    echo "FAIL: UEL inicial ausente" >&2
    fail=1
fi
# UEL final.
if ! tail -c 9 "$OUTPUT" | grep -qF $'\x1B%-12345X'; then
    echo "FAIL: UEL final ausente" >&2
    fail=1
fi

check '@PJL JOB' '@PJL JOB'
check '@PJL ENTER LANGUAGE = PCL' 'ENTER LANGUAGE'
check '\x1BE\x1B&l' 'PCL reset + page format'
check '\x1B\*b1030m' 'Brother compression mode 1030'
check '1030M\x0C' 'end raster + form feed'
check '@PJL EOJ' '@PJL EOJ'

# Conta blocks <N>w (regex Perl com lookbehind ASCII).
BLOCKS=$(grep -oP --binary-files=text '\d+w' "$OUTPUT" | wc -l)
if [[ $BLOCKS -lt 2 ]]; then
    echo "FAIL: esperado >= 2 blocks, achou $BLOCKS" >&2
    fail=1
fi

if [[ $fail -eq 0 ]]; then
    echo "Teste integração: $SIZE bytes, $BLOCKS blocks Brother format OK."
    exit 0
fi
exit 1
