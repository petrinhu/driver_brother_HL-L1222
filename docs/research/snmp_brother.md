# Brother SNMP stack — análise estática de BrMuSNMP.dll

Decompilação Ghidra 12.0.4 de `BrMuSNMP.dll` (Brother iPrint&Scan / SoftwareUpdateNotification). Tempo: 3min28s. Output bruto em [`ghidra/BrMuSNMP_full.txt`](ghidra/BrMuSNMP_full.txt).

## Identidade

| Campo | Valor |
|:---|:---|
| Arquitetura | PE32 i386 native |
| Tamanho | 3.4 MB (SoftwareUpdateNotification) — 180 KB no firmware updater |
| Subsystem | Windows GUI 5.01 |
| Exports | **41** |

## API exports (41 funções)

### Lifecycle

- `Init`, `Init2` — inicialização do stack.
- `Load`, `LoadEx`, `LoadSnmpOrHttps`, `QuickLoad` — carrega context SNMP.
- `Quit` — cleanup.
- `WinsockStart`, `WinsockClose` — gerenciamento Winsock.

### Query/Set MIB

- **`GetSetMIBs`** / `GetSetMIBs2` / `GetSetMIBs2V6` — get/set arbitrários (v4/v6).
- **`GetSetMIBsSnmpOrHttps`** / `GetSetMIBsV6SnmpOrHttps` — wrapper que escolhe SNMP UDP ou HTTPS REST conforme device support.
- **`SetMibViaHttps`** — força HTTPS path.
- `GetValue`, `GetValueEx`, `GetValuesEx` — getters de OID singular ou batch.

### Discovery

- **`BroadCastLoad`** / `BroadCastLoadBind` — broadcast SNMP discovery (announce + bind socket UDP).
- `GetBroadCastSize`, `GetBroadCastValue` — extrai resposta broadcast.

### Auth e address

- **`ConfirmPasswordViaHttps`** — validação de senha do device via HTTPS.
- `SetAddress`, `SetAddressInfo`, `SetIP2` — configura target.
- `GetIP`, `GetMyIPAddress` — local IP.
- `SetWaitTime` — timeout.

### Diagnóstico

- `Get_VersionInfo` — versão da DLL.
- `GetError_Sts`, `GetError_Idx` — último erro.
- `OidMessClear`, `SetOidMess` — buffer de OID message.
- `SetOperation` — modo (read/write/walk).

### Mains internas

- `gmain`, `gmain2`, `gmain2_timeout` — event loop interno.
- `snmp_init`, `snmp_init2` — init layer SNMP propriamente dito.

## OIDs Brother enterprise

Strings extraídas confirmam Brother usa **enterprise OID 1.3.6.1.4.1.2435**:

```
1.3.6.1.4.1.2435.2.4.3.2435.5.39.6.0
```

Esse OID é provavelmente um "device function identifier" (sub-tree 2.4.3.2435.5.39.6 → leaf 0).

## "Phoenix" framework

BrMuSNMP referencia paths HTTP REST do framework Brother **Phoenix**:

- `phoenix/mib` — endpoint REST que aceita queries MIB como HTTP requests.
- `phoenix/device_info?src=template` — query de identidade do device.
- `PHOENIX_ALL_CAPABILITY` — query agregada de capacidade.

Mensagens de log indicam fallback:

```
%s Phoenix Support.
%s Phoenix Not Support.
%s phoenix_request Error : %s
```

Logo, Brother **prefere Phoenix REST** quando o device suporta, e cai para SNMP UDP/HTTPS quando não. Isso é o motivo das variantes `*Https` em quase todos os exports.

## Pipeline SNMP-or-HTTPS

```
Cliente BRAdmin/iPrint&Scan
  ↓
BrMuSNMP::GetSetMIBsSnmpOrHttps()
  ↓
Tenta Phoenix REST primeiro?
  ↓
Se ok → HTTP/HTTPS para phoenix/mib com payload OID+value
Se não → SNMP UDP 161 (padrão IETF)
```

## Implicação para o projeto driver_brother_hl_l1222

A HL-L1222 é modelo entry-level **USB-only**, sem rede. Logo:

- **Phoenix HTTPS path**: não aplicável (sem IP, sem servidor HTTP no device).
- **SNMP UDP**: idem.
- **Broadcast discovery**: idem.

`BrMuSNMP.dll` é principalmente **irrelevante** para nossa HL-L1222. Documentado aqui para completude do RE e referência em modelos Brother com rede (MFC-L9570CDW etc).

Para a HL-L1222, o canal de management equivalente é via **PJL DINQUIRE/INFO** sobre USB Bulk IN — já implementado em `src/infra/usb/BackchannelReader.{hpp,cpp}` + `BrotherPrinterStatus.{hpp,cpp}` desde E14.

## Status

- ✅ Decompile Ghidra de 17 funções principais (wrappers finos).
- ✅ Identificação do framework Phoenix (REST MIB).
- ✅ OID Brother enterprise confirmado.
- 📦 Não implementar — fora de escopo HL-L1222.