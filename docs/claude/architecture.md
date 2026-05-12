# Architecture

Separação estrita em 4 camadas, enforcada por [`CONTRACT.md`](../../CONTRACT.md) (RFC 2119). Dependências fluem **só pra dentro**:

```
gui (Qt6 MVVM)              src/gui/         MainWindow, StatusTab, AdminTab,
                                              PressureTab, LogViewerWidget,
                                              TelemetryClient, PrintQueueModel
        ↓
daemon (orchestration)      src/daemon/      PrintDaemon (socket server + USB
                                              polling loop)
        ↓
domain (pure C++20)         src/domain/      IPrinterEncoder, IPrinterStatus,
                                              ILogger, ITelemetry interfaces +
                                              entities (PrintJob, JobConfig,
                                              StatusInfo, etc).
        ↑
infra (adapters)            src/infra/       BrotherBlockEncoder, Mode9Codec,
                                              CupsGateway, TelemetryServer,
                                              StructuredLogger,
                                              BackchannelReader,
                                              BrotherPrinterStatus,
                                              UsbDiscovery, UsbFlowController,
                                              BrCryptoPjl, HttpToUsbBridge,
                                              BrotherAdminJob, BrcmPackage
```

## Regras de fluxo

- **Domain** é header-only (`Domain` INTERFACE target em CMake). Zero deps em Qt, CUPS, sockets. Apenas STL + `<cstdint>`.
- **Infra** implementa interfaces de Domain via DIP. Encoder isolado de Qt/CUPS pra unit testing contra mock data.
- **Daemon** é runtime composition root: opens socket, polls USB/PJL, escreve JSON audit, streams chunks via encoder (`process_chunk()` API per E3.2).
- **GUI** desacoplada de daemon via socket telemetry. **Nunca** importa código do daemon diretamente.

## Cross-layer leaks = violação contrato

Exemplos proibidos:
- SQL em `src/gui/`.
- Qt header em `src/domain/`.
- CUPS header em `src/daemon/`.
- libusb em `src/domain/`.

Detectou? Abrir item `AUD-*` em `TODO.md` em vez de fazer commit silencioso.

## Subsistemas extras (pós-v1.0)

| Subsistema | Local | Função |
|:---|:---|:---|
| HTTP-USB Bridge | `src/infra/http/` + `src/cli/bridge_main.cpp` | REST gateway sobre pipeline CUPS |
| Crypto EDPK | `src/infra/crypto/` | BrCryptoPjl (SHA-256 KDF + AES-256-GCM) |
| BRCM admin | `src/infra/brcustom/` | Pacotes BRCM0001 |
| USB discovery | `src/infra/usb/UsbDiscovery.*` | sysfs scan VID 04f9 |
| Backchannel | `src/infra/usb/BackchannelReader.*` | Bulk IN telemetria PJL |
| Flow control | `src/infra/usb/UsbFlowController.*` | Anti-trave grandes arquivos |
