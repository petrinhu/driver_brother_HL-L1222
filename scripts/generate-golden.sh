#!/usr/bin/env bash
# Gera fixtures binárias usando o pipeline OFICIAL Brother:
#
#   PostScript -> ghostscript -sDEVICE=bit -> raster cru -> rawtobr3 -> .prn
#
# Output .prn = bytes que o driver oficial Brother enviaria à HL-L1222.
# Usa esses bytes como golden para comparar com nosso driver.
#
# Uso:
#   scripts/generate-golden.sh INPUT.ps OUT_NAME [resolution] [paper]
#
# Exemplo:
#   scripts/generate-golden.sh tests/fixtures/raster/hello.ps hello 600 A4
set -euo pipefail

if [[ $# -lt 2 ]]; then
    echo "Uso: $0 INPUT.ps OUT_NAME [resolution=600] [paper=A4]" >&2
    exit 1
fi

INPUT_PS="$1"
OUT_NAME="$2"
RES="${3:-600}"
PAPER="${4:-A4}"

REPO="$(dirname "$(realpath "$0")")/.."
# NOTA: rawtobr3 + rc/func files do driver Brother oficial foram removidos
# do repo (eram material RE em exemplos/rpm/). Para regenerar golden binary,
# obter cópia local do RPM Brother oficial e exportar paths via env:
#   BR_RAWTOBR3=/path/rawtobr3 BR_RC=/path/rc BR_FUNC=/path/func ./generate-golden.sh ...
RAWTOBR3="${BR_RAWTOBR3:-$REPO/exemplos/rpm/lpd/x86_64/rawtobr3}"
RC_FILE="${BR_RC:-$REPO/exemplos/rpm/inf/brHLL1222rc}"
FUNC_FILE="${BR_FUNC:-$REPO/exemplos/rpm/inf/brHLL1222func}"
OUT_DIR="$REPO/tests/fixtures/golden"

if [[ ! -x "$RAWTOBR3" ]]; then
    echo "ERROR: rawtobr3 não encontrado em $RAWTOBR3"
    echo "Exporte BR_RAWTOBR3=/path/rawtobr3 (Brother RPM oficial)"
    exit 1
fi

mkdir -p "$OUT_DIR"

# Tabela de papéis (extraída de lpdfilter Brother @ 600dpi, valores fixos)
declare -A PAPER_W PAPER_H
PAPER_W[A4]=4961;     PAPER_H[A4]=7016
PAPER_W[Letter]=5100; PAPER_H[Letter]=6600
PAPER_W[Legal]=5100;  PAPER_H[Legal]=8400
PAPER_W[A5]=3505;     PAPER_H[A5]=4960

W="${PAPER_W[$PAPER]:-}"
H="${PAPER_H[$PAPER]:-}"
if [[ -z "$W" ]]; then
    echo "ERRO: papel '$PAPER' não na tabela. Use A4|Letter|Legal|A5." >&2
    exit 2
fi

# Reescala para resolução solicitada (tabela é 600dpi)
if [[ "$RES" == "300" ]]; then
    W=$((W / 2)); H=$((H / 2))
elif [[ "$RES" == "1200" ]]; then
    W=$((W * 2)); H=$((H * 2))
fi

FLAGS=$(grep '^flags1=' "$FUNC_FILE" | cut -d= -f2)
OFFSET=$(grep '^offset=' "$FUNC_FILE" | cut -d= -f2)

GS_RAW="$OUT_DIR/${OUT_NAME}_raster.bit"
PRN="$OUT_DIR/${OUT_NAME}.prn"

echo ">>> Renderizando PostScript via ghostscript ${RES}dpi ${W}x${H}"
gs -q -dNOPROMPT -dNOPAUSE -dSAFER -sDEVICE=bit \
   -r"${RES}" -g"${W}x${H}" \
   -sOutputFile="$GS_RAW" \
   "$INPUT_PS" -c quit

GS_SIZE=$(stat -c %s "$GS_RAW")
echo "    raster: $GS_SIZE bytes"

echo ">>> Codificando via rawtobr3 (Brother oficial)"
echo "    flags=$FLAGS offset=$OFFSET tamanho=${W}x${H}"
"$RAWTOBR3" -rc "$RC_FILE" -flags "$FLAGS" -offset "$OFFSET" "${W}x${H}" \
    < "$GS_RAW" > "$PRN"

PRN_SIZE=$(stat -c %s "$PRN")
echo ">>> Golden: $PRN ($PRN_SIZE bytes)"
echo ">>> Razão de compressão: $(awk -v a="$GS_SIZE" -v b="$PRN_SIZE" 'BEGIN{printf "%.2f%%", (b/a)*100}')"
echo ""
echo ">>> Primeiros 64 bytes:"
hexdump -C "$PRN" | head -4
echo ""
echo ">>> Últimos 64 bytes:"
xxd "$PRN" | tail -4
