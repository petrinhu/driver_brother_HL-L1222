# Fixtures USB ground-truth

Capturas reais de tráfego USB entre o driver oficial Brother (CUPS pipeline
em Fedora 43) e a impressora HL-L1222 (VID 0x04F9 PID 0x0738) com hardware
plugado.

## Arquivos

| Nome | Origem | Descrição |
| :--- | :--- | :--- |
| `brother_official_print.pcap` | `tcpdump -i usbmon3 -U` | Captura completa: 3 pacotes Bulk OUT, 17094 bytes total. Job texto "Arquivo de texto.txt" via lp/CUPS. |
| `brother_official_print.bin` | concat dos 3 pacotes OUT | Stream contínuo PJL+PCL+raster que o driver oficial enviou. Ground truth para validar nosso encoder. |

## Como reproduzir

```bash
sudo timeout 90 tcpdump -i usbmon3 -U -w /tmp/print_oficial.pcap
# em outro terminal: lp -d HLL1222 algum_arquivo.txt
mkdir /tmp/decoded
python3 scripts/usb-decode.py /tmp/print_oficial.pcap /tmp/decoded/
cat /tmp/decoded/0001_OUT.bin /tmp/decoded/0002_OUT.bin /tmp/decoded/0003_OUT.bin > stream.bin
```

## Achados (mai/2026)

- **Compression mode**: `\x1B*b1030m` (lowercase `m`) — Brother proprietary,
  não é PCL Mode 9 padrão.
- **Block format**: `<N>w\x00<L><data>` onde N=bytes do bloco+2,
  L=número de linhas (geralmente 0x80=128 lines/band).
- **Linha em branco**: codificada como 1 byte `0xFF`.
- **Linha não-vazia**: `<num_edits><commands>` (Mode9 delta) ou,
  primeira de banda sem seed, `1` + um INSERT cobrindo toda a linha.
- **End raster**: `1030M\x0C` (uppercase `M` + form feed).
- **PJL header completo** (driver oficial):
  ```
  \x1B%-12345X
  @PJL
  @PJL SET LOGINUSER="..."
  @PJL PRINTLOG ITEM = 1,PRINTER
  @PJL PRINTLOG ITEM = 2,Wed,06 May 2026 09:15:32
  @PJL PRINTLOG ITEM = 3,<user>
  @PJL PRINTLOG ITEM = 4,<host>
  @PJL SET JOBTIME = YYYYMMDDhhmmss
  @PJL JOB NAME="<filename>"
  @PJL SET STRINGCODESET=UTF8
  @PJL SET RAS1200MODE = OFF
  @PJL SET RESOLUTION = 600
  @PJL SET ECONOMODE = OFF
  @PJL SET SOURCETRAY = TRAY1
  @PJL SET MEDIATYPE = REGULAR
  @PJL SET ORIENTATION = PORTRAIT
  @PJL SET PAGEPROTECT = AUTO
  @PJL SET OUTBIN = AUTO
  @PJL JOBSETTINGLOG ...
  @PJL ENTER LANGUAGE = PCL
  ```
- **PCL setup completo** (driver oficial):
  ```
  \x1B"E"          PCL reset
  \x1B&l26a6d1E    Combined: A4 + line spacing 6 + top margin 1
  \x1B&l1001H      Paper source 1001 (Brother-specific?)
  \x1B&u600D       Unit of measure 600 dpi
  \x1B*t600R       Raster resolution 600
  \x1B&l1X         Copies = 1
  \x1B&l0S         Simplex
  \x1B*b1030m      Brother compression mode 1030 (lowercase!)
  ```
- **Footer**:
  ```
  1030M\x0C        End raster + form feed
  \x1B%-12345X
  @PJL EOJ NAME="<filename>"
  \x1B%-12345X
  ```

## Implicações

L1222 entry-level firmware NÃO implementa PCL5 raster commands (`*b9M`,
`*b<N>W`, `*r1A`, `*rC`). Aceita exclusivamente o formato proprietário
Brother PCL Mode 1030 (ver layout acima).

Confirmado em 2 auditorias empíricas:
- 2026-05-06 (commit 142d206): RLE byte-pair legacy descartado.
- 2026-05-06 (re-test pós-fix Mode9Codec): PCL5 standard via
  `Mode9PclEncoder` (89 KB output bem-formado) também descartado;
  PAGECOUNT inalterado, sem warming up.

`BrotherBlockEncoder` (formato proprietário decifrado) é o único caminho
funcional para L1222. `Mode9PclEncoder` foi removido do código (era
artefato morto). Modelos Brother PCL5-compliant (HL-2270DW etc.)
poderiam reutilizar Mode9Codec com novo encoder Strategy se houver
demanda — fora do escopo L1222-only.
