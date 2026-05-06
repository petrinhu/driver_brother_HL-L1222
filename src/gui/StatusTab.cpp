#include "StatusTab.hpp"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QString>
#include <QVBoxLayout>

#include <utility>

namespace {

QString fmt_code(std::uint32_t code) {
    if (code == 0) return QStringLiteral("—");
    QString suffix;
    switch (code) {
        case 10001: suffix = QStringLiteral(" (READY)"); break;
        case 10003: suffix = QStringLiteral(" (WARMING UP)"); break;
        case 10006: suffix = QStringLiteral(" (PRINTING)"); break;
        case 40000: suffix = QStringLiteral(" (SLEEP)"); break;
        default:
            if (code >= 30000 && code < 50000) suffix = QStringLiteral(" (warning)");
            else if (code >= 50000) suffix = QStringLiteral(" (ERROR)");
            break;
    }
    return QString::number(code) + suffix;
}

}  // namespace

StatusTab::StatusTab(std::unique_ptr<IPrinterStatus> status,
                     int poll_interval_ms, QWidget* parent)
    : QWidget(parent),
      status_(std::move(status)),
      timer_(new QTimer(this)),
      code_lbl_(new QLabel(QStringLiteral("—"), this)),
      display_lbl_(new QLabel(QStringLiteral("—"), this)),
      online_lbl_(new QLabel(QStringLiteral("—"), this)),
      page_count_lbl_(new QLabel(QStringLiteral("—"), this)),
      model_lbl_(new QLabel(QStringLiteral("—"), this)),
      serial_lbl_(new QLabel(QStringLiteral("—"), this)),
      firmware_lbl_(new QLabel(QStringLiteral("—"), this)),
      toner_bar_(new QProgressBar(this)),
      drum_bar_(new QProgressBar(this)),
      coverage_lbl_(new QLabel(QStringLiteral("—"), this)),
      jam_count_lbl_(new QLabel(QStringLiteral("—"), this)),
      next_care_lbl_(new QLabel(QStringLiteral("—"), this)),
      refresh_btn_(new QPushButton(tr("Atualizar agora"), this)),
      toggle_poll_btn_(new QPushButton(tr("Pausar polling"), this)) {

    toner_bar_->setRange(0, 100);
    toner_bar_->setFormat(QStringLiteral("%v%"));
    drum_bar_->setRange(0, 100);
    drum_bar_->setFormat(QStringLiteral("%v%"));

    auto* layout = new QVBoxLayout(this);

    auto* status_box = new QGroupBox(tr("Status atual"), this);
    auto* status_form = new QFormLayout(status_box);
    status_form->addRow(tr("CODE:"), code_lbl_);
    status_form->addRow(tr("Display:"), display_lbl_);
    status_form->addRow(tr("Online:"), online_lbl_);
    status_form->addRow(tr("Page count:"), page_count_lbl_);
    layout->addWidget(status_box);

    auto* id_box = new QGroupBox(tr("Identidade"), this);
    auto* id_form = new QFormLayout(id_box);
    id_form->addRow(tr("Modelo:"), model_lbl_);
    id_form->addRow(tr("Serial:"), serial_lbl_);
    id_form->addRow(tr("Firmware:"), firmware_lbl_);
    layout->addWidget(id_box);

    auto* sup_box = new QGroupBox(tr("Suprimentos"), this);
    auto* sup_form = new QFormLayout(sup_box);
    sup_form->addRow(tr("Toner:"), toner_bar_);
    sup_form->addRow(tr("Drum:"), drum_bar_);
    sup_form->addRow(tr("Cobertura:"), coverage_lbl_);
    layout->addWidget(sup_box);

    auto* maint_box = new QGroupBox(tr("Manutenção"), this);
    auto* maint_form = new QFormLayout(maint_box);
    maint_form->addRow(tr("Atolamentos:"), jam_count_lbl_);
    maint_form->addRow(tr("Próx. cuidado (pgs):"), next_care_lbl_);
    layout->addWidget(maint_box);

    auto* btn_row = new QHBoxLayout();
    btn_row->addWidget(refresh_btn_);
    btn_row->addWidget(toggle_poll_btn_);
    btn_row->addStretch();
    layout->addLayout(btn_row);
    layout->addStretch();

    connect(refresh_btn_, &QPushButton::clicked, this, &StatusTab::refresh);
    connect(toggle_poll_btn_, &QPushButton::clicked, this, [this]() {
        set_polling(!timer_->isActive());
    });
    connect(timer_, &QTimer::timeout, this, &StatusTab::refresh);

    timer_->start(poll_interval_ms);
    refresh();
}

StatusTab::~StatusTab() = default;

void StatusTab::set_polling(bool on) {
    if (on) {
        timer_->start();
        toggle_poll_btn_->setText(tr("Pausar polling"));
    } else {
        timer_->stop();
        toggle_poll_btn_->setText(tr("Retomar polling"));
    }
}

void StatusTab::refresh() {
    if (!status_) return;

    auto info = status_->printer_status();
    code_lbl_->setText(fmt_code(info.code));
    display_lbl_->setText(QString::fromStdString(info.display));
    online_lbl_->setText(info.online ? tr("Sim") : tr("Não"));
    page_count_lbl_->setText(info.page_count
        ? QString::number(*info.page_count)
        : QStringLiteral("—"));

    auto id = status_->printer_identity();
    model_lbl_->setText(id.model
        ? QString::fromStdString(*id.model) : QStringLiteral("—"));
    serial_lbl_->setText(id.serial
        ? QString::fromStdString(*id.serial) : QStringLiteral("—"));
    QString fw;
    if (id.firmware_id) fw += QString::fromStdString(*id.firmware_id);
    if (id.firmware_ver) fw += QStringLiteral(" v") + QString::fromStdString(*id.firmware_ver);
    if (id.model_code) fw += QStringLiteral(" / ") + QString::fromStdString(*id.model_code);
    firmware_lbl_->setText(fw.isEmpty() ? QStringLiteral("—") : fw);

    auto sup = status_->supply_levels();
    toner_bar_->setValue(sup.toner_remaining_pct.value_or(0));
    drum_bar_->setValue(sup.drum_remaining_pct.value_or(0));
    coverage_lbl_->setText(sup.coverage_pct
        ? QString::number(*sup.coverage_pct) + QStringLiteral("%")
        : QStringLiteral("—"));

    auto alerts = status_->maintenance_alerts();
    jam_count_lbl_->setText(alerts.jam_count
        ? QString::number(*alerts.jam_count) : QStringLiteral("—"));
    next_care_lbl_->setText(alerts.next_care_pages
        ? QString::number(*alerts.next_care_pages) : QStringLiteral("—"));
}
