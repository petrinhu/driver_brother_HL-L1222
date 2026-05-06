#!/usr/bin/env python3
"""E17.1.2 - Decodifica pcap usbmon em pares request/response binários.

Lê um pcap capturado por `scripts/usb-capture.sh`, filtra apenas pacotes
endereçados ao device Brother (VID 0x04F9, PID 0x0738), separa Bulk OUT
e Bulk IN em arquivos de transação `<idx>_<dir>.bin` no diretório de saída.

Formato pcap usbmon (Linux): cada frame começa com `pcap_usb_header_mmapped`
de 64 bytes; tipo de transferência em offset 9 (`URB_TYPE`), direção em
offset 10 (URB transfer type bit 7), endpoint em offset 10.

Estrutura simplificada:
    +0   id (u64)
    +8   urb_type (char)        'S'=submit, 'C'=callback, 'E'=error
    +9   transfer_type (u8)     0=isoc, 1=intr, 2=ctrl, 3=bulk
    +10  endpoint (u8)          bit 7 = direção (1=IN, 0=OUT)
    +11  device_address
    +12  bus_id (u16)
    +14  setup_flag (u8)
    +15  data_flag (u8)
    +16  ts_sec (s64)
    +24  ts_usec (s32)
    +28  status (s32)
    +32  urb_length (u32)
    +36  data_length (u32)      <- payload size
    +40  setup[8]
    +48  iso_pad/error_count/numdesc (varies)
    +64  payload

Uso:
    scripts/usb-decode.py CAPTURA.pcap OUT_DIR/

Saída:
    OUT_DIR/0001_OUT.bin    primeiro Bulk OUT
    OUT_DIR/0002_IN.bin     primeira Bulk IN
    OUT_DIR/manifest.txt    log textual ordenado
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path
from typing import Iterator, NamedTuple

USBMON_HEADER_LEN = 64
TRANSFER_TYPE_BULK = 3


class UsbPacket(NamedTuple):
    seq: int
    urb_type: str
    transfer_type: int
    direction: str  # "IN" | "OUT"
    endpoint: int
    bus: int
    device: int
    data: bytes
    ts: float


def read_pcap(path: Path) -> Iterator[UsbPacket]:
    """Itera pacotes usbmon do pcap. Suporta DLT_USB_LINUX_MMAPPED (220) e
    DLT_USB_LINUX (189)."""
    with path.open("rb") as fh:
        # Global header (24 bytes): magic, vmaj, vmin, thiszone, sigfigs, snaplen, network
        ghdr = fh.read(24)
        if len(ghdr) < 24:
            raise SystemExit(f"{path}: pcap muito curto")
        magic = ghdr[:4]
        if magic == b"\xa1\xb2\xc3\xd4":
            endian = ">"
        elif magic == b"\xd4\xc3\xb2\xa1":
            endian = "<"
        else:
            raise SystemExit(f"{path}: magic {magic!r} desconhecido")
        _, _, _, _, _, network = struct.unpack(f"{endian}HHiIII", ghdr[4:])
        if network not in (189, 220):
            raise SystemExit(f"{path}: link-type {network} não é usbmon")

        seq = 0
        while True:
            rec = fh.read(16)
            if not rec:
                break
            if len(rec) < 16:
                break
            ts_sec, ts_usec, incl_len, _orig_len = struct.unpack(f"{endian}IIII", rec)
            payload = fh.read(incl_len)
            if len(payload) < USBMON_HEADER_LEN:
                continue
            seq += 1
            urb_type = chr(payload[8])
            transfer_type = payload[9]
            endpoint_byte = payload[10]
            direction = "IN" if (endpoint_byte & 0x80) else "OUT"
            endpoint = endpoint_byte & 0x7F
            device = payload[11]
            bus = struct.unpack(f"{endian}H", payload[12:14])[0]
            data_length = struct.unpack(f"{endian}I", payload[36:40])[0]
            data = payload[USBMON_HEADER_LEN : USBMON_HEADER_LEN + data_length]
            ts = ts_sec + ts_usec / 1e6
            yield UsbPacket(
                seq=seq,
                urb_type=urb_type,
                transfer_type=transfer_type,
                direction=direction,
                endpoint=endpoint,
                bus=bus,
                device=device,
                data=data,
                ts=ts,
            )


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("pcap", type=Path, help="captura usbmon")
    ap.add_argument("out_dir", type=Path, help="diretório destino dos .bin")
    ap.add_argument(
        "--device",
        type=lambda s: int(s, 0),
        default=None,
        help="Filtrar apenas address do device (default: aceita todos)",
    )
    ap.add_argument(
        "--include-callback",
        action="store_true",
        help="Inclui pacotes 'C' (callback). Default: só 'S' (submit) com payload OUT, 'C' com payload IN.",
    )
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    manifest_path = args.out_dir / "manifest.txt"

    out_idx = 0
    in_idx = 0
    written = 0
    lines: list[str] = []
    t0: float | None = None

    for pkt in read_pcap(args.pcap):
        if pkt.transfer_type != TRANSFER_TYPE_BULK:
            continue
        if args.device is not None and pkt.device != args.device:
            continue
        if not pkt.data:
            continue
        # Para OUT: dados no submit ('S'). Para IN: dados no callback ('C').
        if pkt.direction == "OUT" and pkt.urb_type != "S" and not args.include_callback:
            continue
        if pkt.direction == "IN" and pkt.urb_type != "C" and not args.include_callback:
            continue
        if t0 is None:
            t0 = pkt.ts
        rel = pkt.ts - t0
        if pkt.direction == "OUT":
            out_idx += 1
            name = f"{out_idx:04d}_OUT.bin"
        else:
            in_idx += 1
            name = f"{in_idx:04d}_IN.bin"
        (args.out_dir / name).write_bytes(pkt.data)
        lines.append(
            f"{pkt.seq:06d}  t+{rel:8.4f}s  {pkt.direction:3s} EP{pkt.endpoint:02X} "
            f"bus={pkt.bus} dev={pkt.device}  {len(pkt.data):6d}B  -> {name}"
        )
        written += 1

    manifest_path.write_text(
        f"# pcap: {args.pcap}\n"
        f"# total bulk packets escritos: {written}\n"
        f"# OUT: {out_idx}, IN: {in_idx}\n"
        + "\n".join(lines)
        + "\n"
    )
    print(f"OK: {written} pacotes ({out_idx} OUT, {in_idx} IN) -> {args.out_dir}")
    print(f"Manifest: {manifest_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
