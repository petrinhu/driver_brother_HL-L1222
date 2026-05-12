#include "StatusTab.hpp"

#include <QDebug>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMetaObject>
#include <QString>
#include <QThread>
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
      blink_timer_(new QTimer(this)),
      led_green_(new QFrame(this)),
      led_orange_(new QFrame(this)),
      led_state_lbl_(new QLabel(QStringLiteral("Off"), this)),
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
      toggle_poll_btn_(new QPushButton(tr("Pausar polling"), this)),
      cap_max_res_lbl_(new QLabel(QStringLiteral("—"), this)),
      cap_engine_lbl_(new QLabel(QStringLiteral("—"), this)),
      cap_features_lbl_(new QLabel(QStringLiteral("—"), this)),
      mtn_total_pages_lbl_(new QLabel(QStringLiteral("—"), this)),
      mtn_last_jam_place_lbl_(new QLabel(QStringLiteral("—"), this)),
      mtn_next_drum_lbl_(new QLabel(QStringLiteral("—"), this)),
      mtn_next_toner_lbl_(new QLabel(QStringLiteral("—"), this)),
      mtn_next_pickup_lbl_(new QLabel(QStringLiteral("—"), this)),
      model_region_lbl_(new QLabel(QStringLiteral("—"), this)),
      model_lang_lbl_(new QLabel(QStringLiteral("—"), this)),
      datetime_lbl_(new QLabel(QStringLiteral("—"), this)) {

    // Painel LEDs imitando o hardware da L1222: Ready (verde) + Status
    // (laranja). Ambos QFrame redondos via stylesheet; estado mapeado
    // de StatusInfo.code via classify_leds() em apply_led_state().
    constexpr int LED_SIZE = 28;
    led_green_->setFixedSize(LED_SIZE, LED_SIZE);
    led_orange_->setFixedSize(LED_SIZE, LED_SIZE);
    led_green_->setFrameShape(QFrame::NoFrame);
    led_orange_->setFrameShape(QFrame::NoFrame);
    led_green_->setAutoFillBackground(true);
    led_orange_->setAutoFillBackground(true);

    toner_bar_->setRange(0, 100);
    toner_bar_->setFormat(QStringLiteral("%v%"));
    drum_bar_->setRange(0, 100);
    drum_bar_->setFormat(QStringLiteral("%v%"));

    auto* layout = new QVBoxLayout(this);

    // Painel LEDs no topo
    auto* led_box = new QGroupBox(tr("Painel LEDs (espelha hardware)"), this);
    auto* led_row = new QHBoxLayout(led_box);
    auto* green_lbl = new QLabel(tr("Ready (verde):"), this);
    auto* orange_lbl = new QLabel(tr("Erro (laranja):"), this);
    led_row->addWidget(green_lbl);
    led_row->addWidget(led_green_);
    led_row->addSpacing(20);
    led_row->addWidget(orange_lbl);
    led_row->addWidget(led_orange_);
    led_row->addSpacing(20);
    led_row->addWidget(led_state_lbl_);
    led_row->addStretch();
    auto* demo_btn = new QPushButton(tr("Demo cycle"), this);
    led_row->addWidget(demo_btn);
    layout->addWidget(led_box);

    // Demo: cicla pelos 6 estados a cada clique. Pausa polling para
    // estado persistir (do contrário próximo refresh sobrepõe).
    connect(demo_btn, &QPushButton::clicked, this, [this]() {
        if (timer_->isActive()) {
            timer_->stop();
            toggle_poll_btn_->setText(tr("Retomar polling"));
        }
        led_state_ = static_cast<LedState>(
            (static_cast<int>(led_state_) + 1) % 6);
        apply_led_state();
    });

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
    maint_form->addRow(tr("Total páginas impressas:"), mtn_total_pages_lbl_);
    maint_form->addRow(tr("Último jam (local):"), mtn_last_jam_place_lbl_);
    maint_form->addRow(tr("Troca drum (pgs):"), mtn_next_drum_lbl_);
    maint_form->addRow(tr("Troca toner (pgs):"), mtn_next_toner_lbl_);
    maint_form->addRow(tr("Troca pickup (pgs):"), mtn_next_pickup_lbl_);
    layout->addWidget(maint_box);

    // E23.3: caixa Capacidades (FunctionCapability).
    auto* cap_box = new QGroupBox(tr("Capacidades"), this);
    auto* cap_form = new QFormLayout(cap_box);
    cap_form->addRow(tr("Resolução máx (dpi):"), cap_max_res_lbl_);
    cap_form->addRow(tr("Engine type:"), cap_engine_lbl_);
    cap_form->addRow(tr("Features:"), cap_features_lbl_);
    layout->addWidget(cap_box);

    // E23.3: caixa Detalhes do modelo + data/hora do device.
    auto* meta_box = new QGroupBox(tr("Metadata"), this);
    auto* meta_form = new QFormLayout(meta_box);
    meta_form->addRow(tr("Região:"), model_region_lbl_);
    meta_form->addRow(tr("Idioma:"), model_lang_lbl_);
    meta_form->addRow(tr("Data/hora device:"), datetime_lbl_);
    layout->addWidget(meta_box);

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
    connect(blink_timer_, &QTimer::timeout, this, [this]() {
        blink_phase_ = !blink_phase_;
        apply_led_state();
    });

    timer_->start(poll_interval_ms);
    blink_timer_->start(500);
    refresh();
}

StatusTab::LedState StatusTab::classify_leds(const StatusInfo& info) const {
    if (!info.online && info.code == 0) return LedState::Off;
    if (!info.online) return LedState::OrangeBlink;
    if (info.code == 0) return LedState::Off;
    if (info.code == 10001) return LedState::GreenSteady;
    if (info.code == 10003 || info.code == 10006) return LedState::GreenBlink;
    if (info.code == 40000) return LedState::BothDim;
    if (info.code >= 50000) return LedState::OrangeSteady;
    if (info.code >= 30000) return LedState::OrangeBlink;
    return LedState::GreenSteady;
}

void StatusTab::apply_led_state() {
    // Cores claramente visíveis em qualquer tema (dark/light).
    const QString off_color = QStringLiteral("#bbbbbb");      // cinza claro
    const QString bright_green = QStringLiteral("#22dd22");
    const QString dim_green = QStringLiteral("#449944");
    const QString bright_orange = QStringLiteral("#ff8c00");
    const QString dim_orange = QStringLiteral("#cc6600");

    QString green_color = off_color;
    QString orange_color = off_color;
    QString state_text;

    switch (led_state_) {
        case LedState::Off:
            state_text = tr("Off (sem sinal)");
            break;
        case LedState::GreenSteady:
            green_color = bright_green;
            state_text = tr("Ready (verde fixo)");
            break;
        case LedState::GreenBlink:
            green_color = blink_phase_ ? bright_green : dim_green;
            state_text = tr("Warming/Printing (verde piscando)");
            break;
        case LedState::OrangeSteady:
            orange_color = bright_orange;
            state_text = tr("Erro fatal (laranja fixo)");
            break;
        case LedState::OrangeBlink:
            orange_color = blink_phase_ ? bright_orange : dim_orange;
            state_text = tr("Aviso/offline (laranja piscando)");
            break;
        case LedState::BothDim:
            green_color = dim_green;
            orange_color = dim_orange;
            state_text = tr("Sleep (ambos atenuados)");
            break;
    }

    led_green_->setStyleSheet(QStringLiteral(
        "background-color: %1; border-radius: 14px; border: 2px solid #222;")
        .arg(green_color));
    led_orange_->setStyleSheet(QStringLiteral(
        "background-color: %1; border-radius: 14px; border: 2px solid #222;")
        .arg(orange_color));
    led_state_lbl_->setText(state_text);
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

void StatusTab::apply_snapshot(const StatusSnapshot& s) {
    // GUI-LEDS.1 instrumentation: log code/online/page_count recebido para
    // diagnosticar LEDs cinza durante print real. Print ativo concorrente
    // pode bloquear backchannel Bulk IN; refresh retorna code=0/online=false
    // e classify_leds() mapeia para Off (cinza). Log permite confirmar.
    const bool query_failed = (s.info.code == 0 && !s.info.online);
    qDebug().nospace() << "StatusTab refresh: code=" << s.info.code
                       << " online=" << s.info.online
                       << " page_count=" << (s.info.page_count
                            ? QString::number(*s.info.page_count) : QStringLiteral("(none)"))
                       << " consecutive_failures=" << consecutive_failures_
                       << " last_known_printing=" << last_known_printing_;

    // GUI-LEDS.3: se query falhou mas estavamos PRINTING/WARMING (codes
    // 10003/10006) no ultimo refresh sucedido, preservar GreenBlink ate
    // 3 falhas consecutivas. Evita "Off entre polls" durante print real.
    constexpr int MAX_FAILURES_PRESERVE = 3;
    if (query_failed && last_known_printing_
        && consecutive_failures_ < MAX_FAILURES_PRESERVE) {
        consecutive_failures_++;
        led_state_ = LedState::GreenBlink;
        qDebug() << "StatusTab: preserve GreenBlink (query fail #"
                 << consecutive_failures_ << " during print)";
        apply_led_state();
        return;  // skip rest dos updates, info vazia
    }

    consecutive_failures_ = 0;
    last_known_printing_ = (s.info.code == 10003 || s.info.code == 10006);
    led_state_ = classify_leds(s.info);
    apply_led_state();
    code_lbl_->setText(fmt_code(s.info.code));
    display_lbl_->setText(QString::fromStdString(s.info.display));
    online_lbl_->setText(s.info.online ? tr("Sim") : tr("Não"));
    page_count_lbl_->setText(s.info.page_count
        ? QString::number(*s.info.page_count)
        : QStringLiteral("—"));

    model_lbl_->setText(s.identity.model
        ? QString::fromStdString(*s.identity.model) : QStringLiteral("—"));
    serial_lbl_->setText(s.identity.serial
        ? QString::fromStdString(*s.identity.serial) : QStringLiteral("—"));
    QString fw;
    if (s.identity.firmware_id) fw += QString::fromStdString(*s.identity.firmware_id);
    if (s.identity.firmware_ver) fw += QStringLiteral(" v") + QString::fromStdString(*s.identity.firmware_ver);
    if (s.identity.model_code) fw += QStringLiteral(" / ") + QString::fromStdString(*s.identity.model_code);
    firmware_lbl_->setText(fw.isEmpty() ? QStringLiteral("—") : fw);

    toner_bar_->setValue(s.supplies.toner_remaining_pct.value_or(0));
    drum_bar_->setValue(s.supplies.drum_remaining_pct.value_or(0));
    coverage_lbl_->setText(s.supplies.coverage_pct
        ? QString::number(*s.supplies.coverage_pct) + QStringLiteral("%")
        : QStringLiteral("—"));

    jam_count_lbl_->setText(s.alerts.jam_count
        ? QString::number(*s.alerts.jam_count) : QStringLiteral("—"));
    next_care_lbl_->setText(s.alerts.next_care_pages
        ? QString::number(*s.alerts.next_care_pages) : QStringLiteral("—"));

    // E23.3: capacidades.
    cap_max_res_lbl_->setText(s.capability.max_resolution_dpi
        ? QString::number(*s.capability.max_resolution_dpi)
        : QStringLiteral("—"));
    cap_engine_lbl_->setText(s.capability.engine_type
        ? QString::fromStdString(*s.capability.engine_type)
        : QStringLiteral("—"));
    QStringList feats;
    if (s.capability.printer.value_or(false)) feats << QStringLiteral("printer");
    if (s.capability.scanner.value_or(false)) feats << QStringLiteral("scanner");
    if (s.capability.fax.value_or(false)) feats << QStringLiteral("fax");
    if (s.capability.duplex.value_or(false)) feats << QStringLiteral("duplex");
    if (s.capability.color.value_or(false)) feats << QStringLiteral("color");
    if (s.capability.wifi.value_or(false)) feats << QStringLiteral("wifi");
    if (s.capability.ethernet.value_or(false)) feats << QStringLiteral("ethernet");
    cap_features_lbl_->setText(feats.isEmpty()
        ? QStringLiteral("—") : feats.join(QStringLiteral(", ")));

    // E23.3: manutenção detalhada.
    mtn_total_pages_lbl_->setText(s.maintenance.total_pages_printed
        ? QString::number(*s.maintenance.total_pages_printed)
        : QStringLiteral("—"));
    mtn_last_jam_place_lbl_->setText(s.maintenance.last_jam_place
        ? QString::fromStdString(*s.maintenance.last_jam_place)
        : QStringLiteral("—"));
    mtn_next_drum_lbl_->setText(s.maintenance.next_drum_replacement_pages
        ? QString::number(*s.maintenance.next_drum_replacement_pages)
        : QStringLiteral("—"));
    mtn_next_toner_lbl_->setText(s.maintenance.next_toner_replacement_pages
        ? QString::number(*s.maintenance.next_toner_replacement_pages)
        : QStringLiteral("—"));
    mtn_next_pickup_lbl_->setText(s.maintenance.next_pickup_roller_replacement_pages
        ? QString::number(*s.maintenance.next_pickup_roller_replacement_pages)
        : QStringLiteral("—"));

    // E23.3: model extras + datetime.
    model_region_lbl_->setText(s.model_extra.region
        ? QString::fromStdString(*s.model_extra.region)
        : QStringLiteral("—"));
    model_lang_lbl_->setText(s.model_extra.language
        ? QString::fromStdString(*s.model_extra.language)
        : QStringLiteral("—"));
    if (s.datetime.raw) {
        // Tenta formatar "YYYY-MM-DD HH:MM:SS" se campos preenchidos.
        if (s.datetime.year && s.datetime.month && s.datetime.day
            && s.datetime.hour && s.datetime.minute && s.datetime.second) {
            datetime_lbl_->setText(QString::asprintf(
                "%04u-%02u-%02u %02u:%02u:%02u",
                *s.datetime.year, *s.datetime.month, *s.datetime.day,
                *s.datetime.hour, *s.datetime.minute, *s.datetime.second));
        } else {
            datetime_lbl_->setText(QString::fromStdString(*s.datetime.raw));
        }
    } else {
        datetime_lbl_->setText(QStringLiteral("—"));
    }
}

void StatusTab::refresh() {
    if (!status_ || query_in_flight_) return;
    query_in_flight_ = true;

    // Roda query em thread worker; resultado entregue ao GUI thread via
    // QMetaObject::invokeMethod (queued connection). Evita bloquear o
    // event loop e ser morto pelo compositor Wayland (>5s = abort).
    auto* worker = QThread::create([this]() {
        StatusSnapshot snap;
        try {
            snap.info = status_->printer_status();
            snap.identity = status_->printer_identity();
            snap.supplies = status_->supply_levels();
            snap.alerts = status_->maintenance_alerts();
            // E23.3: queries extras com soft-fail (interfaces antigas
            // retornam {} via default no IPrinterStatus).
            snap.capability = status_->function_capability();
            snap.maintenance = status_->maintenance_info();
            snap.model_extra = status_->model_info();
            snap.datetime = status_->device_datetime();
        } catch (...) {
            // Fields ficam vazios.
        }
        QMetaObject::invokeMethod(this, [this, snap]() {
            apply_snapshot(snap);
            query_in_flight_ = false;
        }, Qt::QueuedConnection);
    });
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}
