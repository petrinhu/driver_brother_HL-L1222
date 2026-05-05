#include "MainWindow.hpp"
#include "LogViewerWidget.hpp"
#include "PrintQueueModel.hpp"
#include "TelemetryClient.hpp"
#include <QTabWidget>
#include <QListView>
#include <QLabel>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    auto* tabWidget = new QTabWidget(this);

    auto* queueList = new QListView(this);
    auto* queueModel = new PrintQueueModel(this);
    queueList->setModel(queueModel);

    tabWidget->addTab(queueList, tr("Fila de Impressão"));
    tabWidget->addTab(new LogViewerWidget("saude.json", this), tr("Saúde"));
    tabWidget->addTab(new LogViewerWidget("errors.json", this), tr("Erros"));

    setCentralWidget(tabWidget);

    auto* client = new TelemetryClient("/tmp/brhll1222.sock", this);
    connect(client, &TelemetryClient::statusReceived, this, [this](const QString& status) {
        statusBar()->showMessage(tr("Status Daemon: ") + status);
    });

    resize(600, 400);
}
