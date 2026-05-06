"""Integration test: driver_daemon stdin -> stdout pipeline.

Verifica framing Brother proprietário: PJL header + PCL setup com *b1030m
+ block <N>w\x00<L>... + 1030M\x0C + EOJ + UEL.
"""
import os
import re
import subprocess

DAEMON = os.environ.get("DRIVER_DAEMON_BIN", "./build/driver_daemon")
LINE_BYTES = int(os.environ.get("BR_LINE_BYTES", "8"))


def test_driver_output():
    # Input: dois bands completos (256 linhas)
    input_data = bytes([0x00] * (LINE_BYTES * 256))
    env = dict(os.environ)
    env["BR_LINE_BYTES"] = str(LINE_BYTES)

    result = subprocess.run(
        [DAEMON], input=input_data, capture_output=True, env=env, check=True
    )
    out = result.stdout

    assert out.startswith(b"\x1B%-12345X"), "Falta UEL inicial"
    assert b"@PJL JOB" in out, "Falta @PJL JOB"
    assert b"@PJL ENTER LANGUAGE = PCL" in out, "Falta ENTER LANGUAGE"
    assert b"\x1BE\x1B&l" in out, "Falta PCL reset+page format"
    assert b"\x1B*b1030m" in out, "Falta Brother compression mode 1030"
    assert b"1030M\x0C" in out, "Falta end raster + form feed"
    assert b"@PJL EOJ" in out, "Falta @PJL EOJ"
    assert out.endswith(b"\x1B%-12345X"), "Falta UEL final"

    # Pelo menos um block <N>w\x00\x80
    blocks = re.findall(rb"(\d+)w", out)
    assert len(blocks) >= 2, f"Esperado >= 2 blocks, achou {len(blocks)}"

    print(f"Teste integração: {len(out)} bytes, {len(blocks)} blocks Brother format OK.")


if __name__ == "__main__":
    test_driver_output()
