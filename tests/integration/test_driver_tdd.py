"""Integration test: driver_daemon stdin -> stdout pipeline.

Verifica que o output contém o framing esperado (PJL header, PCL setup,
raster row, PCL end, PJL footer) para um input mínimo de uma linha de raster.
"""
import os
import subprocess

DAEMON = os.environ.get("DRIVER_DAEMON_BIN", "./build/driver_daemon")
LINE_BYTES = int(os.environ.get("BR_LINE_BYTES", "8"))


def test_driver_output():
    # Input: exatamente uma linha de raster (LINE_BYTES) + uma segunda diferente
    input_data = bytes([0xAA] * LINE_BYTES) + bytes([0x55] * LINE_BYTES)
    env = dict(os.environ)
    env["BR_LINE_BYTES"] = str(LINE_BYTES)

    result = subprocess.run(
        [DAEMON], input=input_data, capture_output=True, env=env, check=True
    )
    out = result.stdout

    # Estruturas mandatórias
    assert out.startswith(b"\x1B%-12345X"), "Falta UEL inicial"
    assert b"@PJL JOB" in out, "Falta @PJL JOB"
    assert b"@PJL ENTER LANGUAGE=PCL" in out, "Falta ENTER LANGUAGE=PCL"
    assert b"\x1B*b9M" in out, "Falta compression Mode 9 setup"
    assert b"\x1B*r1A" in out, "Falta start raster"
    assert b"\x1B*b" in out and b"W" in out, "Falta raster row command"
    assert b"\x1B*rC" in out, "Falta end raster"
    assert out.endswith(b"\x1B%-12345X"), "Falta UEL final"

    print(
        f"Teste integração: {len(out)} bytes output do daemon, framing PJL+PCL+Mode9 OK."
    )


if __name__ == "__main__":
    test_driver_output()
