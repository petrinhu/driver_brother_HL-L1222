# A3 — UI/UX e Acessibilidade

> Auditoria conforme `AUDITORIAS.md §I5` (Qt6 — Signals/Slots, Model/View, QML, i18n).
> Escopo: `src/gui/` (4 widgets + main).

## 1. Itens avaliados

| Item | Status | Severidade | Observação |
|------|--------|------------|------------|
| Tema Breeze embarcado (preferência universal CLAUDE.md global) | ausente | 🟠 | `main.cpp` não chama `setStyleSheet` nem carrega `.qss` de `:/temas/breeze/`. App abre com tema default do sistema. |
| Internationalization (`tr()`/`QTranslator`) | strings hardcoded em pt-br | 🟠 | "Fila de Impressão", "Saúde", "Erros", "Status Daemon: " sem `tr()`. |
| `setStyleSheet` por widget com cores hardcoded | não há | 🟢 | Zero ocorrências. |
| Navegação por teclado (Tab order, mnemonics) | não verificado | 🟢 | Layout simples, mas sem `setTabOrder()` explícito. |
| Contraste / paleta personalizada | n/a | 🟢 | Sem paleta custom — usa default. |
| Tooltip / acessibilidade (QAccessible) | ausente | 🟢 | Widgets sem `setToolTip()` nem `setAccessibleName()`. |
| Ícones (theme + fallback) | não há | 🟢 | App não usa ícones. |
| Threading: I/O na UI thread | borderline | 🟠 | `LogViewerWidget::refreshLogs` lê arquivo a cada 2s na UI thread. Para arquivo pequeno OK; cresce → bloqueia UI. |
| `connect()` sintaxe tipada (não SIGNAL/SLOT string) | tipada | 🟢 | `MainWindow.cpp:25`, `LogViewerWidget.hpp:22` usam ponteiro de membro. |
| Captura `[=]` com `this` deprecated em C++20 | warning | 🟢 | `MainWindow.cpp:25` — `[=]` captura implícita de `this`; corrigir para `[this, client]`. |
| `QPointer` para lambdas de longa duração | ausente | 🟠 | `TelemetryClient` lambda em MainWindow captura `[=]` sem `QPointer` — risco de UAF se janela fechar antes do socket. |

## 2. Patches sugeridos

### Patch A3-01 — Carregar tema Breeze embarcado

Em `src/gui/main.cpp`, antes de criar `MainWindow`, ler `:/temas/breeze/breeze.qss` via `QFile` e aplicar com `qApp->setStyleSheet(...)`. Setar `QIcon::setFallbackThemeName("breeze-embarcado")`. Requer adicionar `breeze.qss` + ícones em `assets/temas/breeze/` e referenciar via `.qrc`.

### Patch A3-02 — i18n com `tr()`

Substituir literais por `tr("...")` em todos os widgets. Adicionar `lupdate` ao build, gerar `.ts` por idioma, embarcar `.qm` no `.qrc`.

```diff
- tabWidget->addTab(queueList, "Fila de Impressão");
+ tabWidget->addTab(queueList, tr("Fila de Impressão"));
```

### Patch A3-03 — Captura explícita + receiver para auto-disconnect

```diff
- connect(client, &TelemetryClient::statusReceived, [=](QString status) {
-     statusBar()->showMessage("Status Daemon: " + status);
+ connect(client, &TelemetryClient::statusReceived, this, [this](const QString& status) {
+     statusBar()->showMessage(tr("Status Daemon: ") + status);
  });
```

`this` como 3º argumento garante desconexão automática quando MainWindow destruir.

### Patch A3-04 — I/O fora da UI thread

`LogViewerWidget::refreshLogs` deve usar `QtConcurrent::run` ou `QFileSystemWatcher` (event-driven) em vez de polling síncrono.

## 3. Resultado

| Métrica | Valor |
|---------|-------|
| Achados 🔴 críticos | **0** |
| Achados 🟠 importantes | 4 (Breeze, i18n, QPointer, I/O na UI) |
| Achados 🟢 cosméticos | 4 |

**Aprovado funcional** — UI funciona, mas preferências universais (Breeze, i18n) não atendidas. Estado: ressalvas.
