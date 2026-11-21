# CI

Estado medido em 20/11/2026.

## Estado atual

- O repositório não tem CI ativo.
- Host único: GitHub (`github.com/petrinhu/driver_brother_HL-L1222`).
- Não existe `.github/workflows/` na árvore, e a API do GitHub lista 0 workflows para o repositório.
- O README não tem badge de CI. Os badges atuais são estáticos: versão, licença, padrão C++, plataforma, testes e release.

## Histórico

- O commit `71c7849` (20/08/2026) removeu os workflows e os scripts de registro de runner do host anterior e deixou o porte do CI pendente.
- O que o CI anterior verificava continua no histórico: `git show --stat 71c7849` lista os arquivos removidos, e `git show 71c7849^:<caminho>` mostra cada um.

## Ao portar o CI

- Os workflows ficam em `.github/workflows/`.
- Decisão do líder de 04/05/2026, registrada como paráfrase na memória do projeto: o CI roda só no host remoto, e não no disco local.
- Depois do porte, atualizar esta página e pôr os badges de CI no README.

## Ver também

- [`build-test.md`](build-test.md): build e testes.
