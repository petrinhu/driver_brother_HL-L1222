#include "MainWindow.hpp"
#include "LogViewerWidget.hpp"
#include "PrintQueueModel.hpp"
#include "TelemetryClient.hpp"
#include <QTabWidget>
#include <QListView>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    auto* tabWidget = new QTabWidget(this);
    
    // Fila
    auto* queueList = new QListView(this);
    auto* queueModel = new PrintQueueModel(this);
    queueList->setModel(queueModel);
    
    tabWidget->addTab(queueList, "Fila de Impressão");
    tabWidget->addTab(new LogViewerWidget("saude.json", this), "Saúde");
    tabWidget->addTab(new LogViewerWidget("errors.json", this), "Erros");
    
    setCentralWidget(tabWidget);
    
    // Telemetria
    auto* client = new TelemetryClient("/tmp/brhll1222.sock", this);
    connect(client, &TelemetryClient::statusReceived, [=](QString status) {
        statusBar()->showMessage("Status Daemon: " + status);
    });

    resize(600, 400);
}
