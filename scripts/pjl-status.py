#!/usr/bin/env python3
"""Smoke test do backchannel: envia @PJL INFO STATUS, lê resposta.

Não depende de driver Brother nem CUPS. Usa /dev/usb/lpN diretamente.
Requer:
  - sudo scripts/usb-prepare.sh executado antes
  - usuário no grupo `lp` (ou rodar com sudo)

Uso:
  scripts/pjl-status.py [--device /dev/usb/lp0] [--query "INFO STATUS"]
                        [--timeout 2.0]

Comandos PJL úteis para a HL-L1222 (de docs/HARDWARE_SPEC.md):
  INFO STATUS              ; READY/BUSY/PAPER OUT/...
  INFO BRFIRMWARE          ; versão firmware
  INFO BRMODELINFO         ; descrição modelo
  DINQUIRE BRMODELCODE     ; código numérico do modelo
  DINQUIRE SERIALNUMPRN    ; serial
  DINQUIRE BRPAGECOUNT     ; total de páginas impressas
"""
from __future__ import annotations

import argparse
import os
import select
import sys
import time
from pathlib import Path

UEL = b"\x1B%-12345X"


def build_query(cmd: str) -> bytes:
    body = f"@PJL {cmd}\r\n".encode("ascii")
    return UEL + b"@PJL\r\n" + body + UEL


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("--device", default="/dev/usb/lp0", type=Path)
    ap.add_argument("--query", default="INFO STATUS")
    ap.add_argument("--timeout", default=2.0, type=float)
    ap.add_argument("--raw-out", default=None, type=Path,
                    help="Salva resposta crua em arquivo")
    args = ap.parse_args()

    if not args.device.exists():
        print(f"ERRO: {args.device} não existe. Rode `sudo scripts/usb-prepare.sh`.",
              file=sys.stderr)
        return 2

    payload = build_query(args.query)
    print(f">>> Query: @PJL {args.query} ({len(payload)} bytes)")
    sys.stdout.write(">>> Bytes enviados: ")
    sys.stdout.write(" ".join(f"{b:02X}" for b in payload[:32]))
    sys.stdout.write(" ...\n" if len(payload) > 32 else "\n")
    sys.stdout.flush()

    fd = os.open(args.device, os.O_RDWR | os.O_NONBLOCK)
    try:
        os.write(fd, payload)

        # Backchannel: drena IN até timeout sem dados
        deadline = time.monotonic() + args.timeout
        buf = bytearray()
        while time.monotonic() < deadline:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                break
            r, _, _ = select.select([fd], [], [], remaining)
            if not r:
                break
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                continue
            if not chunk:
                break
            buf.extend(chunk)
            # Estende deadline por 200ms a partir do último byte recebido
            deadline = time.monotonic() + 0.2

        if not buf:
            print("AVISO: nenhuma resposta backchannel em "
                  f"{args.timeout}s. Impressora pode estar ocupada ou "
                  "comando não reconhecido.", file=sys.stderr)
            return 1

        print(f">>> Resposta ({len(buf)} bytes):")
        try:
            text = buf.decode("ascii", errors="replace")
        except Exception:
            text = "<binário>"
        print(text)

        if args.raw_out:
            args.raw_out.write_bytes(bytes(buf))
            print(f">>> Raw -> {args.raw_out}")

        return 0
    finally:
        os.close(fd)


if __name__ == "__main__":
    sys.exit(main())
