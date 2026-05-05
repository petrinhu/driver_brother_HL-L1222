#!/usr/bin/env python3
import os
import subprocess
import sys

DAEMON = os.environ.get("DRIVER_DAEMON_BIN", "./build/driver_daemon")

def run_sandbox():
    print("Iniciando Sandbox de Conformidade Binária...")

    # 1. Obter arquivo de dump original (assumimos que existe em data/raw/captured/original.bin)
    original_dump = "data/raw/captured/original.bin"
    if not os.path.exists(original_dump):
        print(f"AVISO: Arquivo original não encontrado: {original_dump}; pulando sandbox.")
        sys.exit(0)

    # 2. Processar o mesmo input pelo nosso driver
    # Simulamos o fluxo: original -> driver_daemon -> sandbox_output.bin
    with open(original_dump, "rb") as inp, open("sandbox_output.bin", "wb") as out:
        subprocess.run([DAEMON], stdin=inp, stdout=out, check=True)
    
    # 3. Comparar binariamente
    result = subprocess.run(["python3", "tests/scripts/compare_binary.py", original_dump, "sandbox_output.bin"], capture_output=True, text=True)
    
    if result.returncode == 0:
        print("CONFORMIDADE ATINGIDA: O output do driver é idêntico ao original.")
    else:
        print("FALHA: Divergência binária detectada.")
        print(result.stdout)
        sys.exit(1)

if __name__ == "__main__":
    run_sandbox()
