import os
import subprocess

DAEMON = os.environ.get("DRIVER_DAEMON_BIN", "./build/driver_daemon")

def test_driver_output():
    # Cria um input de teste
    input_data = b"\xAA" * 5
    with open("test_input.bin", "wb") as f:
        f.write(input_data)

    # Gera output usando o driver (simulando via pipe)
    # Como não temos um pipe direto no teste, chamamos o binário do daemon
    with open("test_output.bin", "wb") as out, open("test_input.bin", "rb") as inp:
        subprocess.run([DAEMON], stdin=inp, stdout=out, check=True)
        
    # Compara com o esperado (header PJL + 5 bytes RLE [5, 0xAA] + footer)
    # Header: \x1B%-12345X@PJL JOB NAME="DRV_JOB"\n@PJL ENTER LANGUAGE=PCL\n
    # Footer: \x1B%-12345X
    header = b"\x1B%-12345X@PJL JOB NAME=\"DRV_JOB\"\n@PJL ENTER LANGUAGE=PCL\n"
    footer = b"\x1B%-12345X"
    expected = header + b"\x05\xAA" + footer
    
    with open("expected.bin", "wb") as f:
        f.write(expected)
        
    # Executa o script de comparação
    result = subprocess.run(["python3", "tests/scripts/compare_binary.py", "expected.bin", "test_output.bin"], capture_output=True)
    
    assert result.returncode == 0, "Falha na comparação binária!"
    print("Teste de integração TDD passou!")

if __name__ == "__main__":
    test_driver_output()
