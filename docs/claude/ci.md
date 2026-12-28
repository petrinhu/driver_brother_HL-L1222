# CI

GitHub Actions, in `.github/workflows/`. CI runs only on the remote host, never on the local disk (leader's decision of 04/05/2026).

| Workflow | When | What it does |
|:---|:---|:---|
| `ci.yml` | every push, and pull requests from forks | Builds everything on Fedora with ASan and UBSan and runs CTest. |
| `secret-scan.yml` | every push, and pull requests from forks | gitleaks over the whole history, with the rules of `.gitleaks.toml`. |

- **Reuse.** `ci.yml` builds nothing when a green run already had the same content, text (`*.md` and `docs/`) aside. A text push after a red one still builds. A manual run always builds.
- **New test.** An executable named `test_*` in `CMakeLists.txt`, above the CTest block, registers its cases by itself.
- **Skipped tests** are listed, with the count, in the summary of the run.
- **No vulnerability check:** the project pins no third-party code.
- **Not covered:** the printer, `tests/integration/test_bridge_pipeline.sh` (calls the real `lp`), `tests/sandbox/conformity_test.sh` (its capture is not in the repository), the two `tests/integration/test_telemetry*.cpp` (in no CMake target), the fuzz harness, the translations and the RPM.

The CI of the previous host is in the history: `git show --stat 71c7849`.

See also [`build-test.md`](build-test.md).
