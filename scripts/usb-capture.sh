#!/usr/bin/env bash
# E17.1.1 - Captura repetível de tráfego USB para a Brother HL-L1222.
#
# Pré-requisitos:
#   - sudo (modprobe + tcpdump em usbmonN)
#   - Pacotes: tcpdump, kmod, usbutils
#   - Impressora plugada (VID 0x04F9 PID 0x0738)
#
# Uso:
#   sudo scripts/usb-capture.sh OUT_PCAP COMMAND [ARGS...]
#
# Exemplos:
#   sudo scripts/usb-capture.sh hello.pcap lp -d HLL1222 hello.txt
#   sudo scripts/usb-capture.sh status.pcap python3 scripts/pjl-status.py
#   sudo scripts/usb-capture.sh idle.pcap sleep 5    # captura backchannel ocioso
#
# Saída:
#   - $OUT_PCAP : arquivo pcap (formato usbmon)
#   - stdout    : log de bus/device detectados + duração da captura

set -euo pipefail

VID="04f9"
PID="0738"

if [[ $EUID -ne 0 ]]; then
    echo "ERRO: precisa rodar como root (modprobe + tcpdump em usbmonN)." >&2
    exit 1
fi

if [[ $# -lt 2 ]]; then
    echo "Uso: $0 OUT_PCAP COMMAND [ARGS...]" >&2
    exit 1
fi

OUT_PCAP="$1"
shift

echo ">>> Carregando módulo usbmon"
modprobe usbmon

if ! lsusb -d "${VID}:${PID}" >/dev/null 2>&1; then
    echo "ERRO: Brother HL-L1222 (${VID}:${PID}) não encontrada via lsusb." >&2
    echo "Verifique cabo USB e energia da impressora." >&2
    exit 2
fi

# Extrai bus number da linha "Bus NNN Device MMM: ID 04f9:0738 ..."
BUS=$(lsusb -d "${VID}:${PID}" | head -1 | awk '{print $2}' | sed 's/^0*//')
DEV=$(lsusb -d "${VID}:${PID}" | head -1 | awk '{print $4}' | sed 's/://; s/^0*//')

USBMON_IFACE="usbmon${BUS}"

echo ">>> Brother L1222 em Bus ${BUS} Device ${DEV} -> capturando em ${USBMON_IFACE}"
echo ">>> Saída: ${OUT_PCAP}"

# Inicia tcpdump em background, salva PID
tcpdump -i "${USBMON_IFACE}" -U -w "${OUT_PCAP}" >/dev/null 2>&1 &
TCPDUMP_PID=$!

trap 'kill ${TCPDUMP_PID} 2>/dev/null || true' EXIT INT TERM

# Pequeno delay pro tcpdump bindar a interface antes de o comando rodar
sleep 0.5

echo ">>> Executando: $*"
START=$(date +%s.%N)
"$@"
EXIT_CODE=$?
END=$(date +%s.%N)

# Drain final do buffer do tcpdump
sleep 0.5

kill "${TCPDUMP_PID}" 2>/dev/null || true
wait "${TCPDUMP_PID}" 2>/dev/null || true
trap - EXIT INT TERM

DURATION=$(awk -v s="${START}" -v e="${END}" 'BEGIN{printf "%.2f", e-s}')

if [[ -f "${OUT_PCAP}" ]]; then
    SIZE=$(stat -c %s "${OUT_PCAP}")
    echo ">>> Captura: ${SIZE} bytes em ${DURATION}s (comando saiu com ${EXIT_CODE})"
else
    echo "ERRO: pcap não foi criado." >&2
    exit 3
fi

exit "${EXIT_CODE}"
