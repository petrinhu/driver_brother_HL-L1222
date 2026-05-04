#!/usr/bin/env python3
import sys

def compare_files(file1, file2):
    with open(file1, 'rb') as f1, open(file2, 'rb') as f2:
        data1 = f1.read()
        data2 = f2.read()
        
        if data1 == data2:
            print(f"SUCCESS: {file1} e {file2} são idênticos.")
            return 0
        else:
            print(f"FAILURE: {file1} e {file2} são diferentes.")
            return 1

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Uso: ./compare.py <arquivo_original> <arquivo_gerado>")
        sys.exit(2)
    sys.exit(compare_files(sys.argv[1], sys.argv[2]))
