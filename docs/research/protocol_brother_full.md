# Protocolo Brother HL-L1222 — Engenharia Reversa Completa

> Síntese de análise estática nos binários Windows Brother:
> - `BRAdmin.PF.dll`, `BRAdmin.Common.dll` (BRAdmin Pro 4)
> - `ADKCore.dll`, `ADKCore.WinDesktop.Win32.dll` (Brother App Dev Kit)
> - `BRAppDevKitDiscovery.dll`, `BRAppDevKitQuery2.dll`
> - `BrotherUpdateCheck.dll`, `BrotherUpdateCheck.PCL.dll`
> - `FirmwareUpdater.exe` + `.pdb`
> - `FirmwareUpdateCheckLib.dll`, `brml04Wrapper.dll`
>
> Toolchain: `7z` para descompactar installers, `ikdasm` (mono) para
> disassembly IL.

## 1. Identidade USB

```
USB Vendor ID    : 0x04F9 (Brother Industries, Ltd.)
USB Product ID   : ainda não confirmado para HL-L1222 — descobrir
                   via lsusb -v -d 04f9: quando plugada
```

GUIDs de device interface relevantes (ADKCore.WinDesktop.Win32.dll):

| GUID | Uso |
| :--- | :--- |
| `GUID_DEVINTERFACE_USBPRINT` | classe printer USB padrão (kernel `usblp`) |
| `GUID_DEVINTERFACE_INTERNALDEFINITION_USBPRINT` | print interno |
| `GUID_DEVINTERFACE_IPPUSB_PRINT` | IPP-over-USB |
| `GUID_DEVINTERFACE_INTERNALDEFINITION_IPPUSBPRINT` | IPP-USB interno |
| `GUID_DEVINTERFACE_WINUSBHTTPOVERUSB` | HTTP sobre USB |
| `GUID_DEVINTERFACE_WINUSBGENERIC` | WinUSB genérico |
| `GUID_DEVINTERFACE_WINUSBCDS2PJL` | **CDS-to-PJL** (proprietário Brother — provavelmente backchannel) |
| `GUID_DEVINTERFACE_WINUSBSCAN` | scanner |

L1222 sem rede; provável rota: `usblp` clássico para Bulk OUT + Bulk IN.

## 2. Comandos PJL completos (consolidado de todos os binários)

### 2.1 PJL standard (PCL/PJL framing)

```
\x1B%-12345X@PJL                          UEL_START
\x1B%-12345X                              UEL_END
@PJL JOB NAME="..."
@PJL ENTER LANGUAGE = PCL
@PJL EOJ NAME="..."
@PJL SET COPIES=N         (1..5 vistos no rawtobr3, COPY=1..N suporta cópias firmware)
@PJL SET ORIENTATION=PORTRAIT
@PJL SET DUPLEX=...
@PJL SET PRINTQUALITY=DRAFT|NORMAL
@PJL SET RESOLUTION=300|600|1200
@PJL SET PAPER=...
@PJL SET MEDIATYPE=REGULAR|THIN|THICK|THICK2|RECYCLED|ENVELOPES|ENVTHIN|ENVTHICK
@PJL SET SOURCETRAY=AUTO|TRAY1..5|MPTRAY|MANUAL
@PJL SET OUTBIN=...
@PJL SET ECONOMODE=ON|OFF
@PJL SET HQMMODE=ON|OFF
@PJL SET RAS1200MODE=OFF|ON|TRUE
@PJL SET PAPERFEEDSPEED=FULL|HALF
@PJL SET RIGHTMARGIN=N
@PJL SET PAGEPROTECT=AUTO
@PJL SET HOLD=STORE
@PJL SET HOLDKEY=NNNN
@PJL SET HOLDTYPE=PRIVATE
@PJL SET REPRINT=OFF
@PJL SET STRINGCODESET=UTF8
@PJL SET RENDERMODE={0}
@PJL SET BRIMAGEROTATION=ROTATED
@PJL SET AVOIDMAILBOXFULL=ON
@PJL SET AUTOSLEEP=N
@PJL SET TIMEOUTSLEEP=N
@PJL SET COPY=1..5
@PJL SET JOBTIME="..."
@PJL SET JOBNAME="..."
@PJL SET LOGINUSER="..."
@PJL DEFAULT AUTOSLEEP=N
@PJL DEFAULT TIMEOUTSLEEP=N
@PJL DEFAULT DATETIME="..."           (relógio interno)
@PJL DEFAULT DATETIMEOPT="..."
@PJL JOBSETTINGLOG DRIVER="..."
@PJL PRINTLOG ITEM=N,...
```

### 2.2 PJL queries (com resposta via Bulk IN)

```
@PJL DINQUIRE BRMODELCODE             ← código do modelo (numérico)
@PJL DINQUIRE SERIALNUMPRN            ← número de série
@PJL DINQUIRE MACADDRESSBR            ← MAC ethernet (n/a L1222)
@PJL DINQUIRE WMACADDRESSBR           ← MAC wifi (n/a L1222)
@PJL DINQUIRE CHALLENGE               ← desafio cripto (auth)
@PJL DINQUIRE DEVICEVALIDATIONID      ← ID validação device
@PJL DINQUIRE CLOUDMODELNAME          ← nome cloud
@PJL DINQUIRE LSACTIVATIONENABLE
@PJL DINQUIRE LSACTIVATIONVERSION
@PJL DINQUIRE PAGECNTFUNC             ← contadores por função
@PJL DINQUIRE SUPPLYTYPE              ← tipo de suprimento
@PJL DINQUIRE DATETIME                ← relógio interno

@PJL INFO STATUS                      ← READY/BUSY/BUFFER FULL/...
@PJL INFO BRDEVSTATUS                 ← status binário detalhado
@PJL INFO BRSUPPLY                    ← níveis toner/drum
@PJL INFO BRMAINTENANCE               ← alertas
@PJL INFO BRMAINTENANCE2              ← alertas extras
@PJL INFO BRFIRMWARE                  ← versão firmware
@PJL INFO BRMODELINFO                 ← descrição modelo
@PJL INFO ALLSSW                      ← features ativas
@PJL INFO ALLSSWCAPABILITY            ← features disponíveis
@PJL INFO FUNCCAPABILITY              ← capabilities por função
@PJL INFO CONFIG                      ← configuração geral
@PJL INFO DXCONFIG                    ← duplex config (n/a L1222)
```

### 2.3 PJL push (UNSOLICITED, sem polling — chave do E10)

```
@PJL USTATUS DEVICE                   ← snapshot do status atual
@PJL USTATUS DEVICE=ON                ← ativa stream UNSOLICITED via Bulk IN
@PJL SET NOTIFYBRDEVSTATUS=ON         ← push de mudanças de status
@PJL SET NOTIFYBRMAINTENANCE = ON     ← push de alertas de manutenção
@PJL DEFAULT NOTIFYBRDEVSTATUS=ON
@PJL DEFAULT NOTIFYBRMAINTENANCE=ON
```

Combinado com leitura periódica do canal Bulk IN, elimina necessidade
de polling no daemon. Eventos chegam empurrados pela impressora.

### 2.4 PJL controle remoto

```
@PJL EXECUTE MFCREBOOT                ← reboot da impressora
```

### 2.5 PJL firmware update (FirmwareUpdater.exe)

```
@PJL DINQUIRE BRMODELCODE             ← identifica modelo
@PJL INFO BRFIRMWARE                  ← versão atual
@PJL INFO BRFIRMCHECK                 ← verifica compatibilidade
@PJL INFO BRFIRMREADY                 ← pronto pra receber
@PJL INFO BRFIRMSTART                 ← inicia transferência
@PJL SET BRFIRMMEMVER="..."           ← marca versão na memória
```

Sequência crítica; firmware errado pode "brickar" o device.

## 3. Modo proprietário BRCUSTOMMODE / BRCM0001

Subprotocolo binário fora do PCL, descoberto em `BRAdmin.PF.dll` na
classe `Umbrella.PF.Control.Deploy.SettingNativeConvertHelper.PJLWrapper`.

### 3.1 Layout do pacote

```
\x1B%-12345X@PJL\r\n                   ; UEL_START
@PJL ENTER LANGUAGE=BRCUSTOMMODE\r\n
BRCM0001\r\n
begin_header{
command=R|W,reboot=N,size=N,archive=B,encrypt=B
}end_header\r\n
begin_data{
<bytes binários, length = size>
}end_data
\x1B%-12345X                           ; UEL_END
```

### 3.2 Campos do header

| Campo | Valores | Significado |
| :--- | :--- | :--- |
| `command` | `R` (Read=0), `W` (Write=1) | direção da operação |
| `reboot` | `0` (None), `1` (Soft), `2` (Hard) | reboot pós-operação |
| `size` | uint32 | tamanho de `<bytes>` em data |
| `archive` | `0` ou `1` | data está arquivada (zip) |
| `encrypt` | `0` ou `1` | data está cifrada |

### 3.3 Códigos de erro de resposta (`PJLWrapper.ErrorType`)

| Código | Nome | Significado |
| :---: | :--- | :--- |
| 0 | None | OK |
| 1 | DoneWithSomeUnsupportedItems | parcial (alguns itens não-suportados) |
| 2 | PjlUelNotFound | UEL inválido no payload |
| 3 | HeaderError | header malformado |
| 4 | DataError | data block malformado |
| 5 | UnpackError | descompressão falhou |
| 6 | InvalidDataSize | size declarado ≠ size real |
| 7 | InvalidPassword | senha incorreta (encrypt) |
| **8** | **PrinterBusy** | **buffer cheio / impressora ocupada** ← E10 |
| **9** | **MemoryError** | **memória da impressora exaurida** ← E10 |
| 10 | FileAccessError | falha de I/O interna |
| 11 | EncDecError | falha cripto |
| 12 | AttributeError | atributo inválido |

## 4. PML embutido em PJL DMINFO ASCIIHEX

Subprotocolo PML (Printer Management Language, herdado da HP) carregado
dentro do PJL como hex ASCII.

```
@PJL DMINFO ASCIIHEX="<hex bytes>"
```

Constantes vistas em `BRAdmin.PF.dll`:

```
PJL_SFL_SET_START = @PJL DMINFO ASCIIHEX="04000C000200030009000400020001000500010002003F00010000140130"
PJL_SFL_SET_END   = @PJL DMINFO ASCIIHEX="04000C000200030009000400020001000500010002003F000A0000140130"
```

Diferença SFL_SET_START vs SFL_SET_END = um byte na posição 26 (`01` vs
`0A`). Provável marcador de início/fim de transação SFL (Settings File
Library).

Significado de cada par de bytes ainda incógnito; engenharia reversa
adicional necessária. Padrão típico PML: `<class><id_h><id_l><type><len_h><len_l><value...>`.

## 5. Compressão PCL Mode 9 (delta-row) — `BrMode1030Compression`

Encontrado em `ADKCore.dll`, namespace `Brooklyn.DataBuilder`:

### 5.1 Estrutura `Mode9Data`

```csharp
class Mode9Data {
    int      SourceIndex;        // ofset no buffer de origem (linha atual)
    uint16   SourceLength;       // bytes/linha na origem
    int      SeedIndex;          // ofset no buffer seed (linha anterior)
    uint16   SeedLength;         // bytes/linha no seed
    byte[]   DestinationBuffer;  // saída comprimida
    uint16   DestinationLength;  // tamanho atual da saída
    byte[]   Buffer;             // working buffer
}
```

### 5.2 Método `CompressMode9_1030`

Assinatura:
```csharp
static void CompressMode9_1030(byte[] sourceBuffer, byte[] seedBuffer, Mode9Data compData);
```

Princípio (lido do IL, ainda não decompilado completo):
- Compara `sourceBuffer` (linha N) com `seedBuffer` (linha N-1).
- Codifica diferenças como sequência de comandos com flags `0xFD`,
  `0xFE`, `0xFF` (control bytes) seguidos de `(count, byte)` pairs.
- Helper `CheckOptionalByte(buffer, srcIdx, count, &outIdx)` localiza
  delta entre seed e source.
- Helper `SetCommand(buffer, dest, idx, count)` escreve o opcode.
- Output cresce em chunks; primeiro byte do destino guarda contador
  de comandos.

Decompilação completa pendente (ver E13.1).

## 6. Enums Brooklyn.DataControl (catálogo completo)

> 200 enums em ADKCore.dll. Lista parcial dos relevantes para HL-L1222.
> Salvar em `docs/research/brooklyn_enums.txt` se precisar exportar todos.

### BrPageMediaSize
```
UNKNOWN=0, Auto=1, BusinessCard=2, A3=3, A4=4, A5=5, A6=6, B4=7, B5=8,
B6=9, Legal=10, Letter=11, Hagaki=12, Executive=13, Times4x6=14,
PhotoL=15, Photo2L=16, Ledger=17, [+ ~30 outros]
```

### BrDocumentInputBin
```
UNKNOWN=0, Auto=1, Manual=2, Tray1=3, Tray2=4, Tray3=5,
Tray4=6, Tray5=7, Tray6=8, Tray7=9, Tray8=10
```

### BrDocumentDuplex
```
UNKNOWN=0, OneSided=1, TwoSidedLongEdge=2, TwoSidedShortEdge=3
```
(L1222 só `OneSided`.)

### BrDocumentNup (n-up layout)
```
UNKNOWN=0, Normal=1, Nup2in1=2, Nup4in1=3, Nup9in1=4,
Nup16in1=5, Nup25in1=6
```

### BrDensity / BrContrast (5 níveis)
```
UNKNOWN=0, Highest=1, Higher=2, Normal=3, Lower=4, Lowest=5
```

### BrPageOutputQuality
```
UNKNOWN=0, Auto=1, Text=2, Photo=3
```

### BrJpegQuality
```
UNKNOWN=0, Undefined=1, High=2, Normal=3, Low=4
```

### BrPsfFeatureName (chaves de configuração via PSF/PJL)
```
ImageFileTransferProtocol=1, DeviceLanguage=2, DocumentLoader=3,
Density=4, Contrast=5, DocumentDuplex=6, PageOutputColor=7,
PageOutputQuality=8, DocumentInputBin=9, DocumentNup=10,
PageOrientation=11, DocumentCollate=12, PageResolution=13,
PageMediaSize=14, JpegQuality=15, FileType=16
```

### BrConstrained (origem de bloqueio)
```
OTHER=0, Forbidden=1, SecureFunctionLock=2, ActiveDirectory=3, UNKNOWN=4
```

## 7. Codenames internos Brother

| Codename | Uso |
| :--- | :--- |
| `Brooklyn` | namespace raiz dos SDKs (ADKCore, AppDevKit, Discovery, Query2) |
| `Umbrella.PF` | BRAdmin Professional Forms (deploy de configurações) |
| `BRCUSTOMMODE` | sub-protocolo binário sobre PJL |
| `BRCM0001` | versão 0001 do BRCUSTOMMODE |
| `Phoenix` | controle de device (dataControl.IBrPhoenixControl) |
| `Serio` | series de produtos (BrSerioImageSendCaps, BrSerioPrintCaps) |
| `Psf` | Print Settings Format (BrPsfFeature, BrPsfOption, BrPsfLists) |

## 8. Lacunas restantes (ver TODO E12-E16)

1. **PID exato do HL-L1222** — só descobrível com hardware plugado.
2. **Endereços dos endpoints USB Bulk OUT/IN** — `lsusb -v` quando plugada.
3. **Significado dos opcodes PML** — análise BRAdmin.PF.il + observação USB.
4. **Algoritmo Mode 9 byte-exato** — decompilação completa de
   `CompressMode9_1030` no ADKCore.il (já temos IL, falta análise).
5. **Lista exata de comandos PJL aceitos pelo firmware L1222 BR** — só
   descobrível plugando + experimentando (firmware pode aceitar comandos
   que rawtobr3 não emite, ou rejeitar comandos que emite).
6. **Resposta de cada DINQUIRE/INFO** — formato/parser dependem de
   captura USB real.
