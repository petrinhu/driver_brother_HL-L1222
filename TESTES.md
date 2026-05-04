# Guia Completo de Testes, Qualidade e Auditoria

> Documento instrucional para qualquer agente de IA ou engenheiro executar a suíte
> completa de verificação em projetos **C · C++ · Python · Rust · Node.js/TypeScript**.
> As seções T1–T12 e A1–A10 cobrem C/C++/Qt. As seções T13–T15 e A11–A13 cobrem os demais stacks.
> Adapte os caminhos e nomes de módulos conforme o projeto alvo.

---

## Índice

1. [Pré-requisitos e Instalação](#1-pré-requisitos-e-instalação)
2. [T1 — Testes Unitários](#t1--testes-unitários)
3. [T2 — Análise Estática](#t2--análise-estática)
4. [T3 — Fuzzing de Inputs](#t3--fuzzing-de-inputs)
5. [T4 — Análise Dinâmica de Memória](#t4--análise-dinâmica-de-memória)
6. [T5 — Scanning de Dependências](#t5--scanning-de-dependências)
7. [T6 — Teste de APIs](#t6--teste-de-apis)
8. [T7 — Scanning de Binário](#t7--scanning-de-binário)
9. [T8 — Verificação de Secrets](#t8--verificação-de-secrets)
10. [T9 — Teste de Rede](#t9--teste-de-rede)
11. [T10 — SQL Injection](#t10--sql-injection)
12. [T11 — Fuzzing de Protocolos de Rede](#t11--fuzzing-de-protocolos-de-rede)
13. [T12 — Busca de CVEs nas Dependências](#t12--busca-de-cves-nas-dependências)
14. [A1 — Descoberta e Modelagem](#a1--descoberta-e-modelagem)
15. [A2 — Auditoria de Arquitetura e Camadas](#a2--auditoria-de-arquitetura-e-camadas)
16. [A3 — UI/UX e Acessibilidade](#a3--uiux-e-acessibilidade)
17. [A4 — QA Geral C++](#a4--qa-geral-c)
18. [A5 — Análise Estática e Dinâmica C/C++](#a5--análise-estática-e-dinâmica-cc)
19. [A6 — Cobertura de Testes](#a6--cobertura-de-testes)
20. [A7 — Dependências e Acoplamento](#a7--dependências-e-acoplamento)
21. [A8 — Consistência .h vs .cpp](#a8--consistência-h-vs-cpp)
22. [A9 — Análise Arquitetural Geral](#a9--análise-arquitetural-geral)
23. [A10 — Relatório Final de Auditoria](#a10--relatório-final-de-auditoria)
24. [Classificação de Problemas](#classificação-de-problemas)
25. [Formato de Patch](#formato-de-patch)

---

## T1 — Testes Unitários

**Objetivo:** verificar que cada módulo se comporta conforme especificado de forma isolada.

**Ferramenta:** QtTest (embutido no Qt6) ou Google Test.

**Critério de aprovação:** 0 falhas. Cobertura mínima de 70% nos módulos críticos.

---

## T2 — Análise Estática

**Objetivo:** detectar bugs, má práticas e problemas de segurança sem executar o código.

**Ferramentas:** `cppcheck` + `clang-tidy`.

---

## T4 — Análise Dinâmica de Memória

**Objetivo:** detectar vazamentos de memória, acessos inválidos e comportamento indefinido em runtime.

**Ferramentas:** AddressSanitizer (ASan) + UndefinedBehaviorSanitizer (UBSan).

---

## T8 — Verificação de Secrets

**Objetivo:** garantir que nenhuma credencial, token ou chave privada foi commitada no repositório.

**Ferramentas:** `gitleaks` + `trufflehog`.

---

## T10 — SQL Injection

**Objetivo:** verificar que as queries SQLite são seguras contra injeção de SQL.

**Ferramenta:** `sqlmap` + revisão manual de prepared statements.

---

## T12 — Busca de CVEs nas Dependências

**Objetivo:** identificar vulnerabilidades conhecidas (CVE) nas bibliotecas usadas pelo projeto.

**Ferramentas:** `trivy` + `grype` + consulta a NVD/OSV.

---

## T14 — Integração (Sandbox)

**Objetivo:** Validação fim-a-fim contra fontes de verdade (Dumps binários).

---

## A2 — Auditoria de Arquitetura e Camadas

**Objetivo:** validar que nenhuma camada viola as regras de dependência da arquitetura.

**Critério de aprovação:** zero violações críticas (API em widget, SQL em domínio).

---

## A3 — UI/UX e Acessibilidade

**Objetivo:** verificar qualidade visual, contraste, navegação por teclado e conformidade com boas práticas.

---

## A10 — Relatório Final de Auditoria

**Objetivo:** consolidar todos os resultados em um único documento com score, problemas e patches.

**Entregável obrigatório:** documento com score global (0-100), sumário de problemas e patches unificados.
