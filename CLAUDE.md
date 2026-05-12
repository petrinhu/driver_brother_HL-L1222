# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Test

CMake + Ninja preferred (matches CI). Configure once:

```bash
mkdir -p build && cd build
cmake .. -GNinja -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

Targets defined in `CMakeLists.txt`:
- `test_encoder` — GTest unit suite for the RLE/PJL encoder.
- `brhll1222gui` — Qt6 desktop GUI (AUTOMOC enabled).
- `Domain` — header-only INTERFACE library exposing `src/` to dependents.

Run tests (mirrors `.forgejo/workflows/driver.yaml`):

```bash
./build/test_brother_block_encoder           # GTest unit (encoder principal)
bash tests/integration/test_driver_tdd.sh    # integration TDD
bash tests/sandbox/conformity_test.sh        # binary conformity vs original dump
```

Run a single GTest case:

```bash
./build/test_encoder --gtest_filter=TestSuiteName.TestName
```

System dependencies (Fedora 43 minimal, from CI): `gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel gtest-devel gmock-devel`.

## Install / Run

`scripts/install.sh` builds, deploys binary to `/usr/local/bin/brhll1222d`, registers `scripts/brhll1222d.service` as a systemd unit, then `systemctl enable --now brhll1222d`. Requires sudo.

CUPS integration: PPD lives under `exemplos/rpm/cupswrapper/brother-HLL1222-cups-en.ppd` (referenced from `README.md` step 3). Filter binary path `/usr/lib/cups/filter/brhll1222filter`.

Daemon IPC: Unix socket `/tmp/brhll1222.sock` (telemetry server); audit logs in repo-root `saude.json` and `errors.json`.

## Architecture

Strict 4-layer separation enforced by `CONTRACT.md` (RFC 2119, mandatory). Dependencies flow inward only:

```
gui (Qt6 MVVM)              src/gui/         — MainWindow, TelemetryClient, PrintQueueModel
        ↓
daemon (orchestration)      src/daemon/      — PrintDaemon (socket server + USB polling loop)
        ↓
domain (pure C++20)         src/domain/      — IPrinterEncoder interface, PrintJob entity
        ↑
infra (adapters)            src/infra/       — BrotherL1222Encoder (RLE+PJL), CupsGateway, TelemetryServer
```

- **Domain** is header-only (`Domain` INTERFACE target). Zero deps on Qt, CUPS, sockets.
- **Infra** implements `IPrinterEncoder` via DIP — encoder isolated from Qt and CUPS for unit testing against mock data.
- **Daemon** is the runtime composition root: opens socket, polls USB/PJL state, writes JSON audit, streams chunks through encoder (`process_chunk()` API for scalability per E3.2).
- **GUI** is decoupled from daemon via socket telemetry — never imports daemon code directly.

Cross-layer leaks (SQL in GUI, Qt in domain, CUPS in daemon) are contract violations — open an `AUD-*` item in `TODO.md` rather than landing them silently.

## Project conventions

- **C++20** mandatory (`CMAKE_CXX_STANDARD 20`, `CXX_STANDARD_REQUIRED ON`).
- **TDD red/green/refactor** for every domain/encoder change. Tests live alongside layer being tested: `tests/unit/` (GTest), `tests/integration/` (bash end-to-end), `tests/sandbox/` (bash binary conformity).
- **Authoritative docs** (do not duplicate, link instead):
  - `CONTRACT.md` — engineering contract (SOLID, layers, security, RFC 2119).
  - `TESTES.md` — testing & audit procedures.
  - `AGILE.md` — methodology, sprint cadence, DoD.
  - `AUDITORIAS.md` — audit checklist.
  - `DEPLOY_CHECKLIST.md` — deploy gating (7-phase irreversible-change protocol).
  - `TODO.md` — single source of truth for backlog (épicos/histórias/tarefas, format from skill `tab_pendencias`). Do not create `PENDENCIAS.md` or `BACKLOG.md` parallels.
- **License**: PolyForm-Noncommercial-1.0.0. Project ships non-commercial only.

## CI

Codeberg Forgejo Actions, defined in `.forgejo/workflows/driver.yaml`. Runs on `codeberg-small` label inside `fedora-minimal:43` container. Self-hosted runner registration handled by `scripts/auto_register.sh` and `scripts/register_runner.sh` (consumes `$FORGEJO_TOKEN` from environment — secret stored in `~/.config/secrets/forgejo.env`, never committed).

The `runner/` subdirectory is a vendored Forgejo Runner (Go) — its own README, Makefile, and Dockerfile. Do not edit unless updating runner version.

## Reference assets

- `exemplos/` — vendored upstream Brother driver materials (PPD, original cupswrapper). Treat as read-only reference for the reverse-engineering work tracked in épico **E1**. Never delete without confirmation.
- `exemplos/win/` — driver Windows oficial Brother + DLLs proprietárias (gitignored, ~890 MB). **Apenas para reverse engineering estático.** Nenhum binário Brother deve ser linkado/carregado/distribuído pelo nosso código. Quando conhecimento extraído via análise estática vira código, gerar arquivo próprio em `src/` sob licença PolyForm-NC (zero bytes Brother em runtime). Ver `docs/research/win_driver_analysis.md` §"Policy de Reverse Engineering" para lista de artifacts próprios já gerados (Mode9Codec, BrotherBlockEncoder, BackchannelReader, etc).
- `expected.bin` — golden binary output used by `tests/sandbox/conformity_test.sh`.
- `data/`, `logs/` — runtime artifacts, gitignored where applicable.
