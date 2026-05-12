# Build & Test

CMake + Ninja preferred (matches CI). Configure once:

```bash
mkdir -p build && cd build
cmake .. -GNinja -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

Targets defined em `CMakeLists.txt` (principais):

- `test_brother_block_encoder` — GTest unit do encoder Brother PCL Mode 1030 atual.
- `test_mode9` — GTest do Mode9Codec (delta-row).
- `test_br_crypto_pjl` — GTest do BrCryptoPjl (SHA-256 KDF + AES-GCM).
- `test_http_bridge` — GTest do HttpToUsbBridge.
- `test_print_daemon` / `test_logger` / `test_pjl_parser` / `test_backchannel_reader` / `test_printer_status` / `test_flow_controller` / `test_usb_discovery` / `test_brcm_package` / `test_admin_job` / `test_telemetry_event`.
- `brhll1222d` (daemon), `brhll1222gui` (Qt6), `brhll1222-admin` / `brhll1222-bridge` / `brhll1222-edpk` (CLIs), `rastertobrother` (CUPS filter), `usb-decode`.
- `Domain` — header-only INTERFACE library.

Run tests (mirrors `.forgejo/workflows/driver.yaml`):

```bash
./build/test_brother_block_encoder
bash tests/integration/test_driver_tdd.sh
bash tests/sandbox/conformity_test.sh
```

Rodar todos unit tests:

```bash
for t in build/test_*; do $t; done
```

Run a single GTest case:

```bash
./build/test_brother_block_encoder --gtest_filter=TestSuiteName.TestName
```

System dependencies (Fedora 43 minimal, from CI):

```
gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel
cups-devel openssl-devel gtest-devel gmock-devel
```
