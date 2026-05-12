# Brother USB transport stack — análise de brlm04a.dll + BRAdmin.UsbNative.dll

Decompilação Ghidra 12.0.4. Decompiles em [`ghidra/brlm04a_full.txt`](ghidra/brlm04a_full.txt) e [`ghidra/BRAdmin_UsbNative.txt`](ghidra/BRAdmin_UsbNative.txt).

## brlm04a.dll — Brother Layer Manager 04A

- **Tipo**: native PE32 i386 (1.8 MB).
- **Exports**: 7.
- **Função**: abstração polimórfica de transport USB para devices Brother.

### Arquitetura

Dois globals chave:

```
DAT_101a6848 = device_count (int)
DAT_101a6844 = device_table (Device* array)
```

Cada `Device` é objeto C++ com vtable nos primeiros 4 bytes:

```
vtable[0] = destructor(int /* deleteFlag */)
vtable[1] = ???
vtable[2] = pre_close()         // offset 0x08
vtable[3] = Send(buf, len)      // offset 0x0c
vtable[4] = Receive(buf, len)   // offset 0x10
```

### Variantes de Open

| Export | Tipo de transport | Notas |
|:---|:---|:---|
| `OpenDeviceWinUSB(vid, pid, out_handle, ...)` | WinUSB userspace driver | Bulk transfer direto |
| `OpenDeviceWinUSBLowLevel(vid, pid, out_handle, name, name_len, ...)` | WinUSB com seletor por nome | Suporta múltiplos devices |
| `OpenDeviceWindowsPrinter(printer_name_wstr, ...)` | Windows Print Spooler API | `OpenPrinter` + `WritePrinter` |
| `OpenDeviceWindowsPrinterLowPriolity` | Idem com low-priority queue | Print jobs em background |

### Send/Receive/Close

Polimórficos via vtable. Iteram `DAT_101a6844` (lookup linear) procurando `param_1` no device table; quando achado, despacham para `vtable[N]` do device.

Pattern típico:

```cpp
int Send(Device* d, void* buf, size_t len) {
    for (int i = 0; i < device_count; ++i) {
        if (device_table[i] == d) {
            return d->vtable[Send_slot](buf, len);
        }
    }
    return 5;  // device not found
}
```

Retorna `5` (não encontrado) ou o que o impl retornar.

## BRAdmin.UsbNative.dll — wrapper SETUPAPI

- **Tipo**: native PE32 i386.
- **Exports**: 6 (`Connect`, `Close`, `EnumerateDevices`, `Read`, `Write`, `FreeBuffers`).
- **Imports**: SETUPAPI.dll (`SetupDiGetClassDevsW`, `SetupDiEnumDeviceInterfaces`, `SetupDiGetDeviceInterfaceDetailW`, `CM_Get_Device_IDW`).

Usa SETUPAPI para enumerar device interfaces USB e abrir handle via `CreateFileW` + `DeviceIoControl` (típico WinUSB stack-on-top).

Classes C++ vistas em strings:

```
Brooklyn::Platform::Win32::BrUsb::UsbDeviceInfoValidator
Brooklyn::Platform::Win32::BrUsb::UsbPrinterInfoValidator
Brooklyn::Platform::Win32::BrUsb::UsbScannerInfoValidator
Brooklyn::Platform::Win32::BrUsb::UsbDocumentScannerInfoValidator
```

Validadores filtram devices enumerados por categoria (printer/scanner/document scanner).

## Equivalente Linux no nosso projeto

Tanto `brlm04a` quanto `BRAdmin.UsbNative` são **Windows-specific wrappers**. Em Linux, o equivalente direto é **libusb** (`libusb_open`, `libusb_bulk_transfer`, `libusb_close`) ou `/dev/usb/lpN` via kernel `usblp`.

No projeto `driver_brother_hl_l1222`, já temos:

| Brother Win | Linux equivalente nosso |
|:---|:---|
| `OpenDeviceWinUSB(vid, pid)` | `BackchannelReader::open()` em `src/infra/usb/BackchannelReader.cpp` (libusb_open_device_with_vid_pid) |
| `OpenDeviceWindowsPrinter(name)` | CUPS backend `usb` (libusb) ou `/dev/usb/lp0` via kernel |
| `Send(buf, len)` | `BackchannelReader::send_query()` → `libusb_bulk_transfer` OUT |
| `Receive(buf, len)` | `BackchannelReader::poll()` → `libusb_bulk_transfer` IN |
| `Close()` | `BackchannelReader::close()` |
| `EnumerateDevices()` | `UsbDiscovery::list_brother()` em `src/infra/usb/UsbDiscovery.cpp` (sysfs scan) |
| `Connect()` validators | `UsbDiscovery` filtra VID 0x04F9 |

## Conclusão

Decompile **confirma equivalência funcional** entre o stack Brother Windows e nossa pipeline Linux libusb/sysfs. Nenhum byte ou padrão único do `brlm04a`/`BRAdmin.UsbNative` precisa ser portado — abordagem POSIX já cobre.

## Status

- ✅ Decompile brlm04a: 7 exports (polimórfico USB transport).
- ✅ Decompile BRAdmin.UsbNative: 6 exports (SETUPAPI wrapper).
- ✅ Mapeamento Brother Win → nosso Linux libusb documentado.
- 📦 Sem ação code-side necessária. Já implementado em `BackchannelReader` + `UsbDiscovery`.