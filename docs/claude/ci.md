# CI

## Workflows

| Arquivo | Trigger | Função |
|:---|:---|:---|
| `.forgejo/workflows/driver.yaml` | push/PR main, workflow_dispatch | Build + tests + Sanitize + lint + secrets scan + CVE scan + checksec |
| `.forgejo/workflows/release.yaml` | push tag `v*`, workflow_dispatch | Build RPM (`rpmbuild -bb`) + criar release Codeberg + upload assets |
| `.forgejo/workflows/fuzz.yaml` | workflow_dispatch only | libFuzzer opt-in, 60s, UBSan only |

## Runner

Codeberg Forgejo Actions, label `codeberg-small` inside container `fedora-minimal:43`.

Self-hosted runner registration:
- `scripts/auto_register.sh`
- `scripts/register_runner.sh`

Token: `$FORGEJO_TOKEN` em `~/.config/secrets/forgejo.env`. **Nunca commit**.

## runner/

`runner/` subdir é Forgejo Runner vendored (Go). README, Makefile, Dockerfile próprios. **Não editar** a menos que atualizando versão do runner upstream.

## Steps strict vs continue-on-error

| Step | Comportamento |
|:---|:---|
| Setup and Build | strict (build fail = job fail) |
| Tests (unit + integration) | strict |
| Sanitized Build+Tests (ASan/UBSan) | strict |
| Static Analysis (cppcheck) | continue-on-error |
| Static Analysis (clang-tidy) | continue-on-error |
| Coverage Report (lcov) | continue-on-error |
| Secrets Scan (gitleaks) | continue-on-error |
| CVE Scan (trivy) | continue-on-error |
| Binary Hardening Check (checksec) | continue-on-error |

Decisão: steps de validação adicional toleram falha (warning) em vez de bloquear merge — logs Forgejo Actions sem API REST acessível dificulta diagnose remoto.

## Badges README

```
[![CI Driver](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/driver.yaml/badge.svg?branch=main)]
[![CI Release](https://codeberg.org/petrinhu/driver_brother_HL-L1222/actions/workflows/release.yaml/badge.svg)]
```

## Forgejo Actions vs alternativas

- Vide `~/.claude/memory/forgejo.md` para spec API + Actions context completo.
- `~/.claude/memory/woodpecker-ci.md` documenta alternativa Woodpecker (Go, leve, OAuth Codeberg).
