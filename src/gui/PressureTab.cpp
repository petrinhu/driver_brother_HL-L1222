#include "PressureTab.hpp"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QVBoxLayout>

#include <utility>

PressureTab::PressureTab(QString socket_path, QWidget* parent)
    : QWidget(parent),
      socket_path_(std::move(socket_path)),
      current_bytes_lbl_(new QLabel(QStringLiteral("—"), this)),
      current_code_lbl_(new QLabel(QStringLiteral("—"), this)),
      current_retries_lbl_(new QLabel(QStringLiteral("0"), this)),
      current_watchdog_lbl_(new QLabel(QStringLiteral("—"), this)),
      history_(new QListWidget(this)),
      clear_btn_(new QPushButton(tr("Limpar histórico"), this)) {

    auto* layout = new QVBoxLayout(this);

    auto* cur_box = new QGroupBox(tr("Estado atual"), this);
    auto* cur_form = new QFormLayout(cur_box);
    cur_form->addRow(tr("Bytes em trânsito:"), current_bytes_lbl_);
    cur_form->addRow(tr("Status PJL:"), current_code_lbl_);
    cur_form->addRow(tr("Backpressure retries:"), current_retries_lbl_);
    cur_form->addRow(tr("Watchdog (s restantes):"), current_watchdog_lbl_);
    layout->addWidget(cur_box);

    auto* hist_box = new QGroupBox(tr("Histórico de eventos"), this);
    auto* hist_layout = new QVBoxLayout(hist_box);
    hist_layout->addWidget(history_);
    auto* btn_row = new QHBoxLayout();
    btn_row->addWidget(clear_btn_);
    btn_row->addStretch();
    hist_layout->addLayout(btn_row);
    layout->addWidget(hist_box);

    history_->setUniformItemSizes(true);

    connect(clear_btn_, &QPushButton::clicked, this, &PressureTab::clear_history);

    // Conecta-se ao socket Unix do daemon (TelemetryServer). Os eventos
    // chegam via sinal `readyRead` no socket; cada linha JSON é parseada
    // e despachada para on_event.
    auto* sock = new QLocalSocket(this);
    connect(sock, &QLocalSocket::readyRead, this, [this, sock]() {
        while (sock->canReadLine()) {
            const QByteArray line = sock->readLine().trimmed();
            if (!line.isEmpty()) {
                on_event(QString::fromUtf8(line));
            }
        }
    });
    sock->connectToServer(socket_path_);
}

void PressureTab::on_event(const QString& json_text) {
    const auto doc = QJsonDocument::fromJson(json_text.toUtf8());
    if (!doc.isObject()) {
        return;
    }
    const auto obj = doc.object();
    if (obj.value("event").toString() != "usb_pressure") {
        return;
    }

    const auto bytes_in_flight = obj.value("bytes_in_flight").toVariant().toULongLong();
    const auto code = obj.value("printer_code").toVariant().toUInt();
    const auto display = obj.value("printer_display").toString();
    const auto retries = obj.value("backpressure_retries").toVariant().toUInt();
    const auto wd_left = obj.value("watchdog_seconds_left").toVariant().toUInt();

    current_bytes_lbl_->setText(QString::number(bytes_in_flight));
    current_code_lbl_->setText(QString::number(code) + QStringLiteral(" [")
                                + display.trimmed() + QStringLiteral("]"));
    current_retries_lbl_->setText(QString::number(retries));
    current_watchdog_lbl_->setText(QString::number(wd_left));

    history_->addItem(json_text);
    constexpr int MAX_HIST = 500;
    while (history_->count() > MAX_HIST) {
        delete history_->takeItem(0);
    }
    history_->scrollToBottom();
}

void PressureTab::clear_history() {
    history_->clear();
}
