#include "AdminTab.hpp"

#include "../domain/entities/JobConfig.hpp"
#include "../infra/encoders/BrotherAdminJob.hpp"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <utility>

AdminTab::AdminTab(std::string device_path, QWidget* parent)
    : QWidget(parent),
      device_path_(std::move(device_path)),
      sleep_spin_(new QSpinBox(this)),
      persist_chk_(new QCheckBox(tr("Persistir em nvram (DEFAULT)"), this)),
      economode_chk_(new QCheckBox(tr("Economize toner (ECONOMODE)"), this)),
      hqmmode_chk_(new QCheckBox(tr("Alta qualidade (HQMMODE)"), this)),
      paper_combo_(new QComboBox(this)),
      media_combo_(new QComboBox(this)),
      tray_combo_(new QComboBox(this)),
      copies_spin_(new QSpinBox(this)),
      device_edit_(new QLineEdit(QString::fromStdString(device_path_), this)),
      apply_btn_(new QPushButton(tr("Aplicar"), this)),
      reset_btn_(new QPushButton(tr("Restaurar padrões"), this)),
      preview_(new QTextEdit(this)) {

    sleep_spin_->setRange(1, 99);
    sleep_spin_->setValue(5);
    sleep_spin_->setSuffix(tr(" min"));
    persist_chk_->setChecked(true);

    paper_combo_->addItems({"", "A4", "LETTER", "LEGAL", "EXECUTIVE", "FOLIO",
                            "A5", "B5", "JISB5"});
    media_combo_->addItems({"", "REGULAR", "RECYCLED", "THIN", "THICK", "THICK2"});
    tray_combo_->addItems({"", "AUTO", "TRAY1", "MPTRAY", "MANUAL"});

    copies_spin_->setRange(0, 999);
    copies_spin_->setValue(0);
    copies_spin_->setSpecialValueText(tr("(não setar)"));

    preview_->setReadOnly(true);
    preview_->setFontFamily("monospace");

    auto* layout = new QVBoxLayout(this);

    auto* sleep_box = new QGroupBox(tr("Sleep / Energia"), this);
    auto* sleep_form = new QFormLayout(sleep_box);
    sleep_form->addRow(tr("AUTOSLEEP:"), sleep_spin_);
    sleep_form->addRow(persist_chk_);
    layout->addWidget(sleep_box);

    auto* mode_box = new QGroupBox(tr("Modos de impressão"), this);
    auto* mode_layout = new QVBoxLayout(mode_box);
    mode_layout->addWidget(economode_chk_);
    mode_layout->addWidget(hqmmode_chk_);
    layout->addWidget(mode_box);

    auto* paper_box = new QGroupBox(tr("Papel / Mídia"), this);
    auto* paper_form = new QFormLayout(paper_box);
    paper_form->addRow(tr("Papel:"), paper_combo_);
    paper_form->addRow(tr("Mídia:"), media_combo_);
    paper_form->addRow(tr("Bandeja:"), tray_combo_);
    paper_form->addRow(tr("Cópias:"), copies_spin_);
    layout->addWidget(paper_box);

    auto* dev_box = new QGroupBox(tr("Dispositivo"), this);
    auto* dev_form = new QFormLayout(dev_box);
    dev_form->addRow(tr("Path:"), device_edit_);
    layout->addWidget(dev_box);

    auto* btn_row = new QHBoxLayout();
    btn_row->addWidget(apply_btn_);
    btn_row->addWidget(reset_btn_);
    btn_row->addStretch();
    layout->addLayout(btn_row);

    layout->addWidget(new QLabel(tr("Preview do job admin:"), this));
    layout->addWidget(preview_);

    connect(apply_btn_, &QPushButton::clicked, this, &AdminTab::apply);
    connect(reset_btn_, &QPushButton::clicked, this, [this]() {
        sleep_spin_->setValue(5);
        persist_chk_->setChecked(true);
        economode_chk_->setChecked(false);
        hqmmode_chk_->setChecked(false);
        paper_combo_->setCurrentIndex(0);
        media_combo_->setCurrentIndex(0);
        tray_combo_->setCurrentIndex(0);
        copies_spin_->setValue(0);
        preview_->clear();
    });
}

void AdminTab::apply() {
    JobConfig cfg;
    cfg.job_name = "GUI_ADMIN";
    cfg.auto_sleep = static_cast<std::uint32_t>(sleep_spin_->value());
    cfg.economode = economode_chk_->isChecked();
    cfg.hqm_mode = hqmmode_chk_->isChecked();
    if (paper_combo_->currentIndex() > 0) {
        cfg.paper = paper_combo_->currentText().toStdString();
    }
    if (media_combo_->currentIndex() > 0) {
        cfg.media_type = media_combo_->currentText().toStdString();
    }
    if (tray_combo_->currentIndex() > 0) {
        cfg.source_tray = tray_combo_->currentText().toStdString();
    }
    if (copies_spin_->value() > 0) {
        cfg.copies = static_cast<std::uint16_t>(copies_spin_->value());
    }

    BrotherAdminJob job(cfg, persist_chk_->isChecked());
    auto bytes = job.serialize();

    QString preview = QString::fromUtf8(
        reinterpret_cast<const char*>(bytes.data()),
        static_cast<int>(bytes.size()));
    preview_->setPlainText(preview);

    const std::string path = device_edit_->text().toStdString();
    int fd = ::open(path.c_str(), O_WRONLY);
    if (fd < 0) {
        QMessageBox::warning(this, tr("Erro"),
            tr("Não consegui abrir %1: %2").arg(QString::fromStdString(path),
                                                 QString::fromLocal8Bit(std::strerror(errno))));
        return;
    }
    const auto written = ::write(fd, bytes.data(), bytes.size());
    ::close(fd);
    if (written != static_cast<ssize_t>(bytes.size())) {
        QMessageBox::warning(this, tr("Erro"),
            tr("Write parcial: %1/%2 bytes").arg(written).arg(bytes.size()));
        return;
    }
    QMessageBox::information(this, tr("OK"),
        tr("Admin job de %1 bytes enviado para %2").arg(bytes.size())
            .arg(QString::fromStdString(path)));
}
