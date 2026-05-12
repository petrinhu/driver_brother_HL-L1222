# Project conventions

## Linguagem e padrão

- **C++20** mandatório (`CMAKE_CXX_STANDARD 20`, `CXX_STANDARD_REQUIRED ON`).
- Tipos: `std::optional`, `std::expected`, `[[nodiscard]]`, `std::unique_ptr` / `std::shared_ptr`. Raw `new`/`delete` proibido em application code.
- Build flags estritos: `-Wall -Wextra -Wpedantic -Wshadow`. Hardening em targets: `-fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2` + link `-pie -Wl,-z,relro,-z,now,-z,noexecstack`.

## TDD

- Red/green/refactor para toda mudança domain/encoder.
- Tests por camada:
  - `tests/unit/` — GTest C++ unit.
  - `tests/integration/` — bash end-to-end.
  - `tests/sandbox/` — bash binary conformity (vs `expected.bin`).

## Docs autoritativas

Não duplicar — linkar:

| Doc | Função |
|:---|:---|
| `CONTRACT.md` | engineering contract (SOLID, layers, security, RFC 2119) |
| `TESTES.md` | testing & audit procedures |
| `AGILE.md` | methodology, sprint cadence, DoD |
| `AUDITORIAS.md` | audit checklist (A1 a A10) |
| `DEPLOY_CHECKLIST.md` | deploy gating (7-phase irreversible-change protocol) |
| `TODO.md` | single source of truth backlog (formato `tab_pendencias`) |
| `CHANGELOG.md` | release notes bilíngue (pt-br + en) |

**Nunca** criar `PENDENCIAS.md` ou `BACKLOG.md` paralelos. `TODO.md` é único.

## Licença

PolyForm-Noncommercial-1.0.0. Projeto ships **non-commercial only**.

## Commit conventions

Conventional Commits sempre:
- `feat:`, `fix:`, `refactor:`, `chore:`, `docs:`, `test:`, `perf:`, `style:`, `revert:`.
- Mensagens pt-br ou inglês conforme histórico repo.
- Co-author Claude Opus 4.7 quando applicable.
- **Nunca** `--no-verify` sem pedido explícito.
- **Nunca** `git amend` de commits publicados.

## Anti-patterns proibidos

- Em-dash / en-dash em texto user-facing (hook bloqueia em README/HTML/CHANGELOG).
- `git push --force` em main.
- Modificar arquivos canônicos fora do projeto (vide `~/.claude/CLAUDE.md` regra global).
- Adicionar deps sem justificativa.
- Emojis em código a não ser por pedido explícito.
