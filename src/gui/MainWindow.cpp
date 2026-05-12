#include "MainWindow.hpp"
#include "AdminTab.hpp"
#include "LogViewerWidget.hpp"
#include "PressureTab.hpp"
#include "PrintQueueModel.hpp"
#include "StatusTab.hpp"
#include "TelemetryClient.hpp"

#include "../infra/usb/BackchannelReader.hpp"
#include "../infra/usb/BrotherPrinterStatus.hpp"
#include "../infra/usb/UsbDiscovery.hpp"

#include <QLabel>
#include <QListView>
#include <QStatusBar>
#include <QTabWidget>

#include <memory>
#include <utility>

namespace {

// Wrapper que adia open do device até refresh; permite GUI rodar sem
// hardware (todos os campos voltam vazios mas widget não crasha).
class LazyPrinterStatus : public IPrinterStatus {
public:
    explicit LazyPrinterStatus(std::string device_path)
        : device_path_(std::move(device_path)) {}

    StatusInfo printer_status() override {
        ensure_open();
        if (!status_) return {};
        return status_->printer_status();
    }
    SupplyLevels supply_levels() override {
        ensure_open();
        if (!status_) return {};
        return status_->supply_levels();
    }
    MaintenanceAlerts maintenance_alerts() override {
        ensure_open();
        if (!status_) return {};
        return status_->maintenance_alerts();
    }
    PrinterIdentity printer_identity() override {
        ensure_open();
        if (!status_) return {};
        return status_->printer_identity();
    }

private:
    void ensure_open() {
        if (status_) return;
        reader_ = std::make_unique<BackchannelReader>(device_path_);
        if (reader_->is_open()) {
            // Query roda em thread worker (StatusTab usa QThread::create).
            // Timeout 4s tolera printer em SLEEP que demora warm-up
            // antes de responder a primeira query.
            status_ = std::make_unique<BrotherPrinterStatus>(
                *reader_, std::chrono::milliseconds(4000));
        }
    }

    std::string device_path_;
    std::unique_ptr<BackchannelReader> reader_;
    std::unique_ptr<BrotherPrinterStatus> status_;
};

std::string discover_device() {
    auto found = UsbDiscovery::first_brother_with_node();
    return found ? found->device_node : "/dev/usb/lp0";
}

}  // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    auto* tabWidget = new QTabWidget(this);

    const std::string device = discover_device();

    // Aba 0: Fila de Impressão (existente)
    auto* queueList = new QListView(this);
    auto* queueModel = new PrintQueueModel(this);
    queueList->setModel(queueModel);
    const int filaIdx = tabWidget->addTab(queueList, tr("Fila"));
    tabWidget->setTabToolTip(filaIdx, tr(
        "Dica: print do Brave (ou outro navegador Chromium) pode falhar de "
        "forma intermitente por bug upstream do navegador. Workaround: no "
        "Brave use 'Salvar como PDF' e abra o PDF no Okular para imprimir."));

    // Aba 1: Diagnóstico (E14.2.3) — IPrinterStatus polling.
    auto status_provider = std::make_unique<LazyPrinterStatus>(device);
    tabWidget->addTab(new StatusTab(std::move(status_provider), 5000, this),
                      tr("Diagnóstico"));

    // Aba 2: Configuração (E11.3.2) — BrotherAdminJob via sliders.
    tabWidget->addTab(new AdminTab(device, this), tr("Configuração"));

    // Aba 3: Pressão USB (E10.2.2) — UsbPressureEvent histórico.
    tabWidget->addTab(new PressureTab(QStringLiteral("/tmp/brhll1222.sock"), this),
                      tr("Pressão USB"));

    // Abas 4/5: Logs existentes.
    tabWidget->addTab(new LogViewerWidget("saude.json", this), tr("Saúde"));
    tabWidget->addTab(new LogViewerWidget("errors.json", this), tr("Erros"));

    setCentralWidget(tabWidget);

    auto* client = new TelemetryClient("/tmp/brhll1222.sock", this);
    connect(client, &TelemetryClient::statusReceived, this, [this](const QString& status) {
        statusBar()->showMessage(tr("Status Daemon: ") + status);
    });

    resize(800, 600);
}
