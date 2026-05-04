# Protocolo Brother Raster: HL-L1222 (Validado)

## 1. PJL (Printer Job Language) - Confirmado via String Analysis
Comandos validados a partir do binário `rawtobr3`:
- **Job Start**: `%-12345X@PJL` seguido de `@PJL JOB NAME="..."`
- **Job End**: `@PJL EOJ NAME="..."`
- **Configurações**:
    - `RAS1200MODE`: {TRUE, ON, OFF}
    - `RESOLUTION`: {300, 600, 1200}
    - `PAPERFEEDSPEED`: {HALF, FULL}
    - `ECONOMODE`: {ON, OFF}
    - `SOURCETRAY`: {TRAY1, MANUAL, ...}

## 2. Raster Data (Compressão Brother RLE)
- Algoritmo confirmado: RLE de 3 comandos (Substitute, Repeat, Zero Fill).
- Compatível com implementações `brlaser` (linha.cc).

## 3. Estrutura do Job
- Padding inicial: `128 bytes` de zeros.
- Header PJL: Job Name, Resolução, Tray, Economode.
- Raster: Bandas de 64 linhas.
- Footer: `1030M` + `\f`.

## 4. Status
- [x] Extração RPM concluída.
- [x] Mapeamento validado via strings do binário original.
- [x] Compatibilidade com `brlaser` confirmada.
