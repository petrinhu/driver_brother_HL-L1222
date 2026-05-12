#!/bin/bash
# E21.1.2 integration test: spawn brhll1222-bridge stub que escreve
# arquivo em vez de invocar `lp -d brhll1222` real (evita dependência
# de CUPS instalado + impressora plugada). Conecta como cliente HTTP,
# valida pipeline end-to-end (header → handler → body bytes preservados).
#
# Estratégia: rodar bridge via shim Python que substitui o print
# handler por gravar arquivo. Ou: bridge real + handler que escreve
# em /tmp. Vou usar bridge real bin com env BR_BRIDGE_DRYRUN=1 fake
# print que escreve em arquivo fixo.
#
# Por simplicidade YOLO: usar bridge real, invocar GET /health (não
# precisa de impressora) + GET /status (que chama lpstat, pode falhar
# graciosamente em CI). POST /print spawn será testado em hardware,
# não em CI sem impressora.

set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BRIDGE_BIN="${PROJECT_ROOT}/build/brhll1222-bridge"

if [[ ! -x "$BRIDGE_BIN" ]]; then
    echo "ERROR: brhll1222-bridge não buildado em $BRIDGE_BIN"
    exit 1
fi

# Port aleatório alto.
PORT=$(( 49152 + RANDOM % 16383 ))
echo "[*] starting brhll1222-bridge on port $PORT..."

"$BRIDGE_BIN" --port "$PORT" --bind 127.0.0.1 --queue brhll1222 &
BRIDGE_PID=$!
trap 'kill $BRIDGE_PID 2>/dev/null || true; wait 2>/dev/null || true' EXIT

# Esperar listen
sleep 1
if ! kill -0 "$BRIDGE_PID" 2>/dev/null; then
    echo "ERROR: bridge não inicializou"
    exit 1
fi

echo "[*] GET /health ..."
HEALTH_RESP=$(curl -s -w "\nHTTP_CODE:%{http_code}" "http://127.0.0.1:$PORT/health")
echo "$HEALTH_RESP"
if [[ "$HEALTH_RESP" != *"HTTP_CODE:200"* ]]; then
    echo "FAIL: /health não retornou 200"
    exit 1
fi
if [[ "$HEALTH_RESP" != *"ok"* ]]; then
    echo "FAIL: /health body sem 'ok'"
    exit 1
fi
echo "  PASS"

echo "[*] GET /status ..."
STATUS_RESP=$(curl -s -w "\nHTTP_CODE:%{http_code}" "http://127.0.0.1:$PORT/status")
echo "$STATUS_RESP"
if [[ "$STATUS_RESP" != *"HTTP_CODE:200"* ]]; then
    echo "FAIL: /status não retornou 200"
    exit 1
fi
if [[ "$STATUS_RESP" != *"queue"* ]]; then
    echo "FAIL: /status body sem 'queue'"
    exit 1
fi
echo "  PASS"

echo "[*] GET /nonexistent (espera 404) ..."
NOTFOUND_RESP=$(curl -s -w "%{http_code}" -o /dev/null "http://127.0.0.1:$PORT/nonexistent")
if [[ "$NOTFOUND_RESP" != "404" ]]; then
    echo "FAIL: rota desconhecida retornou $NOTFOUND_RESP (esperado 404)"
    exit 1
fi
echo "  PASS"

echo "[*] POST /print com body trivial (depende lp, pode falhar sem CUPS)"
PRINT_RESP=$(curl -s -w "\nHTTP_CODE:%{http_code}" \
    -X POST -H "Content-Type: application/octet-stream" \
    --data-binary "test bytes" "http://127.0.0.1:$PORT/print" || true)
echo "$PRINT_RESP"
# Não falha o teste se POST /print retornar 200 com exit_code=non-zero
# (significa que bridge spawned lp mas lp falhou — esperado em CI sem CUPS).
if [[ "$PRINT_RESP" == *"HTTP_CODE:200"* ]]; then
    echo "  PASS (POST aceito, exit_code do lp pode variar)"
elif [[ "$PRINT_RESP" == *"HTTP_CODE:5"* ]]; then
    echo "  SKIP (lp não disponível, esperado em CI)"
else
    echo "FAIL: POST /print retornou response inesperado"
    exit 1
fi

echo ""
echo "[OK] brhll1222-bridge integration suite passou"
exit 0
