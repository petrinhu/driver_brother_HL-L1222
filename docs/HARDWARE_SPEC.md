# Brother HL-L1222 — Especificações de Hardware

Fonte oficial: catálogo Brother Brasil, código `CD0110PSESLV2` (junho/2025).
URL pública: https://www.brother.com.br/products/hll1222

> Documento de referência canônica. Toda decisão de design do driver
> (encoder, daemon, PPD, filtro CUPS) deve respeitar estes limites.
> Divergência implica abrir AUD em `TODO.md`.

## Impressão

| Atributo | Valor |
| :--- | :--- |
| Tecnologia | Laser eletrofotográfico monocromática |
| Resolução máxima | 600 × 600 dpi |
| Velocidade | 20 ppm (A4) / 21 ppm (Carta) |
| Tempo da primeira página | < 10 s |
| Duplex automático | **Não** (simplex) |

## Manuseio de papel

| Atributo | Valor |
| :--- | :--- |
| Capacidade entrada | 150 folhas (bandeja única) |
| Capacidade saída | 50 folhas |
| Tamanhos | A4, Carta, Ofício, Fólio, Executivo, A5, B5 |
| Tipos de mídia | Papel comum, papel reciclado |
| Gramatura | 65 a 105 g/m² (17 a 28 lb) |

## Sistema

| Atributo | Valor |
| :--- | :--- |
| Processador | 200 MHz |
| Memória RAM interna | **1 MB** |
| Memória opcional | Indisponível |
| Linguagem de impressora | Brother proprietária (RLE + PJL framing — vide épico E1) |
| Sistemas suportados | Windows 10/11, Server 2016/19/22, **Linux** |

## Conectividade

| Atributo | Valor |
| :--- | :--- |
| Interface | **USB 2.0 Full-Speed** |
| Throughput teórico USB | 12 Mbit/s ≈ 1.5 MB/s |
| Rede ethernet | Não |
| Wi-Fi / Bluetooth | Não |

### USB Device Descriptors (E15.1.2 — confirmado em hardware físico)

Captura via `lsusb -v -d 04f9:0738` em 2026-05-06 com unidade real:

| Campo | Valor |
| :--- | :--- |
| `idVendor` | `0x04F9` (Brother Industries, Ltd) |
| `idProduct` | `0x0738` (HL-L1222) |
| `iManufacturer` | "Brother" |
| `iProduct` | "HL-L1222" |
| `iSerial` | exposto (ex.: `U67645H4L127295`) |
| `bcdUSB` | 2.00 |
| `bcdDevice` | 1.00 |
| `bDeviceClass` | 0 (per-interface) |
| `bMaxPacketSize0` | 64 |
| `bNumConfigurations` | 1 |

Configuration Descriptor:

| Campo | Valor |
| :--- | :--- |
| `bNumInterfaces` | 1 |
| `bmAttributes` | `0xC0` (Self Powered) |
| `MaxPower` | 2 mA (alimentação externa) |

Interface 0 (Printer Class):

| Campo | Valor |
| :--- | :--- |
| `bInterfaceClass` | 7 (Printer) |
| `bInterfaceSubClass` | 1 (Printer) |
| `bInterfaceProtocol` | **2 (Bidirectional)** — confirma backchannel |
| `bNumEndpoints` | 2 |

Endpoints:

| EP | Direção | Tipo | wMaxPacketSize |
| :--- | :--- | :--- | :--- |
| `0x01` | OUT | Bulk | 64 bytes |
| `0x82` | IN  | Bulk | 16 bytes (backchannel) |

**Implicações**:
- Driver MUST whitelist `04F9:0738` em discovery (E15.1.1).
- Backchannel via EP 0x82 IN bulk com pacotes pequenos (16B); ler iterativamente até timeout para coletar respostas PJL completas (E14.1.1).
- Self-powered + 2 mA significa que o computador não fornece energia útil; impressora MUST estar plugada na tomada.

### IEEE 1284 Device ID (verbatim do hardware)

```
MFG:Brother;CMD:PJL,HBP;MDL:HL-L1222;CLS:PRINTER;CID:Brother Laser Type3;
```

**Achado crítico**: `CMD:PJL,HBP` — firmware **NÃO declara PCL** como linguagem aceita. Somente PJL (controle) + HBP (Host-Based Printing proprietária Brother). Apesar disso, testes empíricos mostram que `@PJL ENTER LANGUAGE=PCL` é aceito sem erro pelo firmware (warming up triggered), mas **raster mal-formado é descartado silenciosamente sem incrementar PAGECOUNT** (vide §"Auditoria empírica do encoder atual" abaixo).

### Identidade firmware (capturada via backchannel)

```
@PJL INFO ID
"Brother HL-L1222:84UN11:Ver1.00"
@PJL INFO BRFIRMWARE
MODEL="HL-L1222"
SERIAL="U67645H4L127295"
SPEC=""
FIRMID="MAIN"
FIRMVER="1.00"
```

| Atributo | Valor |
| :--- | :--- |
| Model code | `84UN11` |
| Firmware ID | `MAIN` |
| Firmware version | `1.00` |
| Serial format | `U` + 14 chars alphanum |

### Status codes PJL observados (canal backchannel)

| `CODE=` | `DISPLAY=` | Significado |
| :--- | :--- | :--- |
| `10001` | `"READY           "` | Pronta e ociosa |
| `10003` | `"WARMING UP      "` | Fuser aquecendo (preparando para imprimir) |
| `40000` | `"SLEEP           "` | Modo dormir; comandos podem responder com lag |

`DISPLAY=` é string de 16 chars padded com espaços. `ONLINE=TRUE` aparece em todas as respostas saudáveis.

Formato de resposta padrão para `@PJL INFO STATUS`:

```
@PJL INFO STATUS\r\n
CODE=NNNNN\r\n
DISPLAY="...."\r\n
ONLINE=TRUE\r\n
```

(Terminadores `\r\n`, separador `\x0C` entre respostas concatenadas no buffer.)

### Auditoria empírica do encoder atual (2026-05-06)

Reproduzível via `scripts/test-physical-print.sh`. Procedimento:

1. Wake-up + status pré → `CODE=40000 SLEEP` ou `CODE=10001 READY`.
2. PAGECOUNT pré: `7855` (lido).
3. Geramos raster sintético 200B (100× `0x00` + 100× `0xFF`).
4. Pipeline: `cat raster.bin | build/driver_daemon` → 70 bytes (PJL header + 4B byte-pair RLE + PJL footer) → `dd > /dev/usb/lp0`.
5. Status pós-envio: `CODE=10003 WARMING UP` (fuser aqueceu por ~6s).
6. Status final: volta a `CODE=10001 READY` sem mensagem de erro.
7. PAGECOUNT pós: `7855` — **inalterado**.

**Conclusão**: firmware aceita PJL framing e até esquenta o fuser, mas o corpo `[count, byte]` byte-pair (encoder atual `BrotherL1222Encoder`) **não constitui raster PCL válido** e é descartado silenciosamente. Para o driver funcionar é necessário, no mínimo:

- Comandos PCL escape de start-of-raster (`\x1B*r1A` ou similar) com cabeçalho de página (resolução, margens, dimensões em dots).
- Bloco de raster comprimido em **PCL Compression Mode 9** (Brother BrMode1030, já decompilado em `Mode9Codec`), introduzido por `\x1B*b<N>W` onde `N` = bytes da linha comprimida.
- Comando end-of-raster (`\x1B*rC`).

Sem esse envelopamento, qualquer teste físico vai aparentar sucesso (sem erro de firmware) mas não imprime. Ver TODO `AUD-PCL-RASTER-WRAP`.

## Volume e ciclo

| Atributo | Valor |
| :--- | :--- |
| Ciclo máximo mensal | 12 000 páginas |
| Volume mensal recomendado | 2 000 páginas |
| Toner padrão (TN116) | 1 500 páginas |
| Cilindro (DR116) | 10 000 páginas |

## Físico e energia

| Atributo | Valor |
| :--- | :--- |
| Dimensões (L × P × A) | 340 × 238 × 189 mm |
| Peso | 4,6 kg |
| Voltagem | 110-120 V CA / 50-60 Hz |
| Ruído em impressão | 51 dB |

## Implicações de engenharia

1. **RAM da impressora = 1 MB**. **CORREÇÃO 2026-06-02 (épico BUG-MEM, exp. H6)**:
   a premissa original "aplicar backpressure resolve" foi **REFUTADA empiricamente**.
   O gargalo NÃO é o FIFO de entrada (o firmware engole ≥1,18 MB de stream
   comprimido sem erro), e sim a **RAM de framebuffer de página**: A4 600dpi 1bpp
   = ~4,15 MiB descomprimido = 4× a RAM. MEMORY FULL (`CODE=30016`) dispara no
   RENDER/page-eject, não na recepção. Pacing/chunking/ack NÃO contornam (papel
   laser não pausa mid-página). **O driver oficial Brother falha idêntico a
   600dpi.** Único caminho que imprime página densa: **downscale para 300 dpi**
   (A4 300dpi 1bpp = ~1,04 MiB, cabe na fronteira). Páginas esparsas (texto leve,
   contorno) imprimem a 600dpi porque o working-set comprimido + bands renderizadas
   ficam abaixo de 1 MB. Detalhes: `TODO.md` épico BUG-MEM (MEM.1.1-1.5).
2. **USB 2.0 Full-Speed (1.5 MB/s)**. Página comprimida (RLE) típica
   100-300 KB → ~0.1-0.2 s/página de transmissão pura. Stress tests devem
   calibrar throughput a esse teto.
3. **Encoder MUST suportar apenas 300 dpi e 600 dpi**. Resoluções maiores
   excedem hardware; PPD não deve oferecer.
4. **Sem duplex de hardware**. Todo suporte a impressão frente-e-verso é
   manual (split do job em ímpar + reinserção). PPD não declara `*Duplex`.
5. **Sem rede**. Driver é localhost-only via USB; ITelemetry/socket Unix
   permanece local.
6. **Tipos de papel**. PPD declara apenas comum/reciclado (sem etiquetas,
   transparências, envelopes pesados).

## Comportamento observado em reverse engineering (E1)

> Detalhes em `docs/research/protocol_mapping.md`.

- Job começa com `\x1B%-12345X@PJL JOB NAME="..."\n@PJL ENTER LANGUAGE=PCL\n`.
- Raster comprimido em RLE byte-pair: `(count, byte)` repetido até 255.
- Job termina com `\x1B%-12345X` (footer PJL).
- Não há suporte a PCL5e/6 nem PostScript no firmware da L1222.

## Comparativo: HL-L1222 (Brasil, USB) vs HL-1222WE (Europa, Wi-Fi)

| Característica | L1222 (BR) | HL-1222WE (EU) | Implementável no driver? |
| :--- | :---: | :---: | :--- |
| Wi-Fi | ❌ | ✓ | Hardware-only |
| Ethernet | ❌ | ❌ | Hardware-only |
| Duplex automático | ❌ | ❌ | Hardware-only (oferecer duplex manual via prompt UI) |
| Resolução máx | 600×600 | 2400×600 (HQ1200B) | Hardware-limited |
| Toner save | ✓ | ✓ | `@PJL SET ECONOMODE=ON` |
| Sleep configurável | ✓ | ✓ | `@PJL SET AUTOSLEEP=N` |
| Cópias firmware | ✓ | ✓ | `@PJL SET COPY=N` |

## Comandos PJL aceitos (extraídos de `rawtobr3` Brother oficial)

Lista canônica obtida via `strings exemplos/rpm/lpd/x86_64/rawtobr3` (path histórico, exemplos/ removida 2026-05-12). Driver
deve emitir o subset relevante para HL-L1222 (sem duplex/wi-fi/output bins
físicos extras):

```
@PJL JOB NAME="..."
@PJL SET JOBNAME="..."
@PJL SET LOGINUSER=...
@PJL SET COPY=1..5
@PJL SET RESOLUTION = 300|600
@PJL SET PAPER = (A4|LETTER|LEGAL|EXECUTIVE|A5|B5|FOLIO|...)
@PJL SET MEDIATYPE = (REGULAR|THIN|THICK|THICK2|RECYCLED|ENVELOPES|ENVTHIN|ENVTHICK)
@PJL SET SOURCETRAY = (AUTO|TRAY1|MPTRAY|MANUAL)
@PJL SET ECONOMODE = OFF|ON
@PJL SET HQMMODE = OFF|ON              ; high-quality mode (dithering 1200x600)
@PJL SET RAS1200MODE = OFF|ON|TRUE     ; raster 1200dpi simulado
@PJL SET PAPERFEEDSPEED = FULL|HALF    ; papel pesado pede HALF
@PJL SET RIGHTMARGIN = N
@PJL SET PAGEPROTECT = AUTO
@PJL SET AUTOSLEEP = N
@PJL SET TIMEOUTSLEEP = N
@PJL SET HOLD = STORE                  ; secure print (firmware-dependent)
@PJL SET HOLDKEY = NNNN
@PJL SET HOLDTYPE = PRIVATE
@PJL SET REPRINT = OFF
@PJL SET STRINGCODESET = UTF8
@PJL SET PAGEPROTECT = AUTO
@PJL JOBSETTINGLOG DRIVER = "..."
@PJL PRINTLOG ITEM = N,...
@PJL ENTER LANGUAGE = PCL
@PJL EOJ NAME="..."
```

PCL/raster macros internos do binário que valem investigar quando otimizar:

- `PCLCompressMode9` — modo de compressão PCL alternativo ao byte-pair RLE
  simples; adaptive/delta row compression. Reduz bytes USB 15-30% típico.
- `PCLStartGraphics`/`PCLEndGraphics` — delimita raster por página.
- `PCLSetUnitOfMeasure600` — fixa unidade quando resolução = 600.
- `PCLSetMargins`/`PCLSetTopMargins` — margens hardware.
- `PCLTransRasterCombine` — combina raster com translucent mode (para
  watermarks).

## Status conhecido com drivers open-source de terceiros

- **brlaser** (https://github.com/pdewacht/brlaser) NÃO suporta HL-L1222.
  Issue documentada: LED pisca laranja, nada imprime. Discrepância de
  protocolo entre L1222 e os modelos suportados (HL-1110/1112/1202/etc).
  A `flags1=0000000000000500` em `exemplos/rpm/inf/brHLL1222func` (path
  histórico, exemplos/ removida 2026-05-12) codifica particularidades do
  firmware L1222 que brlaser não envia.

- **HL-1202** (modelo anterior) funciona com brlaser; bom referencial mas
  não substitui driver L1222-específico.

## Comandos PJL Brother proprietários (BR*)

Extraídos de `exemplos/win/brmain/BRAdmin.PF.dll` (BRAdmin Pro 4) e
`exemplos/win/brmain/FirmwareUpdater.exe` (.PDB com símbolos completos)
(paths históricos, exemplos/ removida 2026-05-12).
Estes comandos têm **resposta via canal USB inverso** — são a chave do
backchannel necessário para E10 (anti-trave).

### Status / Info / Identidade

```
@PJL INFO STATUS                      ← READY/BUSY/BUFFER FULL/PAPER OUT/...
@PJL INFO BRFIRMWARE                  ← versão firmware
@PJL INFO BRMODELINFO                 ← descrição modelo
@PJL INFO ALLSSW                      ← features ativas
@PJL INFO ALLSSWCAPABILITY            ← features disponíveis
@PJL DINQUIRE BRMODELCODE             ← model code numérico
@PJL DINQUIRE SERIALNUMPRN            ← número de série
@PJL DINQUIRE MACADDRESSBR            ← MAC ethernet (n/a no L1222)
@PJL DINQUIRE WMACADDRESSBR           ← MAC wifi (n/a no L1222)
@PJL DINQUIRE CHALLENGE               ← desafio cripto (auth)
@PJL DINQUIRE DEVICEVALIDATIONID
@PJL DINQUIRE CLOUDMODELNAME
@PJL DINQUIRE LSACTIVATIONENABLE
@PJL DINQUIRE LSACTIVATIONVERSION
```

### Counters / Manutenção (consulta `@PJL INFO BRINFO*`)

```
BRINFOCOUNTER          ← total de páginas impressas
BRINFOCOVERAGE         ← % cobertura toner agregada
BRINFOCOVERAGEDETAIL   ← cobertura por job
BRINFOFINISHINGCOUNT   ← jobs finalizados
BRINFOJAMCOUNT         ← número de jams totais
BRINFOMAINTENANCE      ← alertas de manutenção
BRINFOMAINTENANCE2     ← alertas adicionais
BRINFONEXTCARE         ← próxima troca recomendada
BRINFOREPLACECOUNT     ← trocas de toner/cilindro feitas
```

### Notificação push (sem polling)

```
@PJL DEFAULT NOTIFYBRDEVSTATUS=ON     ← push de mudança de status
@PJL DEFAULT NOTIFYBRMAINTENANCE=ON   ← push de alertas de manutenção
```

Combinado com o backchannel USB Bulk IN, esses dois comandos eliminam a
necessidade de polling para detectar buffer cheio / paper jam / paper out.

### Controle remoto

```
@PJL EXECUTE MFCREBOOT                ← reboot da impressora
```

### Firmware update (FirmwareUpdater.exe)

```
@PJL INFO BRFIRMCHECK
@PJL INFO BRFIRMREADY
@PJL INFO BRFIRMSTART
@PJL SET BRFIRMMEMVER="..."
```

Fluxo: BRMODELCODE → BRFIRMCHECK → se compatível → BRFIRMREADY → BRFIRMSTART
→ stream do binário → BRFIRMMEMVER. Sequência precisa ser exata; firmware
errado pode "brickar" o dispositivo. Não implementar até teste em modelo
sacrificável.

### Notas importantes

- `URL_PJL_PORT` em BRAdmin.PF.dll sugere TCP framing (porta 54921 mencionada
  em literatura). L1222 USB-only não usa, mas mesmo wrapping de pacote PJL
  pode aplicar via Bulk OUT/IN.
- `Recrypt_PJL` em BRAdmin sugere cripto opcional em payloads (related a
  CHALLENGE). Provavelmente exigido só para operações administrativas
  (firmware update, serial change, etc) — não para print jobs.
- `brlm04a.dll` (~2 MB) em `setup/Install/` do firmware installer NÃO é
  o encoder Brother — é MFC C++ UI framework reutilizado (PropertyPage,
  PropertySheet). Mesma situação de `brml04DllWrapper.dll`. Sem PJL nem
  protocolo. Encoder real provavelmente fica em `ADKCore.dll` ou no
  binário `rawtobr3`.

## Achados das DLLs .NET (BRAdmin Pro 4 + AppDevKit)

Disassembly via `ikdasm` em container mono (Brooklyn é codename interno
Brother dos SDKs).

### USB confirmado
```
Brooklyn.AppDevKit.Discovery.UsbVendor.Brother = 0x04F9
```

### Comandos PJL adicionais (não vistos em rawtobr3)
```
@PJL USTATUS DEVICE                   ← query status
@PJL USTATUS DEVICE=ON                ← habilita push UNSOLICITED
@PJL SET NOTIFYBRDEVSTATUS=ON         ← push de status
@PJL SET NOTIFYBRMAINTENANCE = ON     ← push de manutenção
@PJL INFO BRDEVSTATUS                 ← status binário
@PJL INFO BRSUPPLY                    ← níveis toner/drum
@PJL INFO BRMAINTENANCE               ← alertas
@PJL INFO BRMAINTENANCE2
@PJL INFO FUNCCAPABILITY              ← features do firmware (E11)
@PJL DINQUIRE PAGECNTFUNC             ← contadores por função
@PJL DINQUIRE SUPPLYTYPE
@PJL DINQUIRE DATETIME                ← relógio interno
@PJL DEFAULT DATETIME="..."           ← ajusta relógio
@PJL DEFAULT DATETIMEOPT="..."
```

### Modo proprietário Brother BRCUSTOMMODE
Subprotocolo binário fora do PCL/raster, usado por BRAdmin para queries
administrativas avançadas:

```
@PJL ENTER LANGUAGE=BRCUSTOMMODE\r\nBRCM0001\r\n
@PJL DMINFO ASCIIHEX="<hex-encoded opcodes>"
```

Exemplo de payload visto em `BRAdmin.PF.dll`:
`04000C0002000300090004000200` — opcodes Device Manager (cada byte = 2
chars hex). Significado de cada opcode requer engenharia reversa
adicional (não documentado em strings).

### Codenames internos Brother
Útil para reconhecimento de namespaces durante engenharia reversa:

```
Brooklyn.AppDevKit.*          ← SDK público interno (Discovery, Query2)
Brooklyn.Common.DeviceControl ← controle de device (BrSnmpClient, etc)
Brooklyn.Platform.Win32       ← bindings Windows
ADKCore.dll                   ← core do AppDevKit (suspeita encoder)
```

### O que NÃO está nas DLLs analisadas
- Layout binário exato do RLE Brother (formato PCL Compression Mode 9).
- Significado dos opcodes do `DMINFO ASCIIHEX`.
- Sequência exata do BRCUSTOMMODE / BRCM0001.

Para isso, próximos passos: análise estática `ADKCore.dll` (não disasm
porque é o "core" do dev kit), ou captura de tráfego USB durante print
real do driver Windows oficial.
