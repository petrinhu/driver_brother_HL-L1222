#include "PressureTab.hpp"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

Sparkline::Sparkline(QWidget* parent) : QWidget(parent) {
    setMinimumSize(minimumSizeHint());
}

void Sparkline::push(quint64 value) {
    values_.push_back(value);
    if (values_.size() > MAX_POINTS) {
        values_.pop_front();
    }
    update();
}

void Sparkline::clear() {
    values_.clear();
    update();
}

void Sparkline::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor(245, 245, 245));
    p.setPen(QColor(200, 200, 200));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    if (values_.size() < 2) {
        p.setPen(QColor(150, 150, 150));
        p.drawText(rect(), Qt::AlignCenter, tr("(sem dados)"));
        return;
    }

    const auto [min_it, max_it] = std::minmax_element(values_.begin(), values_.end());
    const quint64 vmin = *min_it;
    const quint64 vmax = *max_it;
    const quint64 vrange = (vmax > vmin) ? (vmax - vmin) : 1;

    const int w = width() - 4;
    const int h = height() - 4;
    const int x0 = 2;
    const int y0 = 2;
    const int n = static_cast<int>(values_.size());
    const double dx = static_cast<double>(w) / static_cast<double>(n - 1);

    QPen line_pen(QColor(40, 100, 200), 1.5);
    p.setPen(line_pen);

    QPointF prev;
    for (int i = 0; i < n; ++i) {
        const double t = static_cast<double>(values_[static_cast<std::size_t>(i)] - vmin)
                       / static_cast<double>(vrange);
        const double x = x0 + dx * i;
        const double y = y0 + h - (h * t);
        if (i > 0) {
            p.drawLine(prev, QPointF(x, y));
        }
        prev = QPointF(x, y);
    }

    // Marca último ponto
    p.setBrush(QColor(40, 100, 200));
    p.setPen(Qt::NoPen);
    p.drawEllipse(prev, 3.0, 3.0);

    // Labels min/max
    p.setPen(QColor(80, 80, 80));
    QFont f = p.font();
    f.setPointSize(7);
    p.setFont(f);
    p.drawText(QRect(2, 2, w, 12), Qt::AlignRight, QString::number(vmax));
    p.drawText(QRect(2, h - 10, w, 12), Qt::AlignRight, QString::number(vmin));
}

PressureTab::PressureTab(QString socket_path, QWidget* parent)
    : QWidget(parent),
      socket_path_(std::move(socket_path)),
      current_bytes_lbl_(new QLabel(QStringLiteral("—"), this)),
      current_code_lbl_(new QLabel(QStringLiteral("—"), this)),
      current_retries_lbl_(new QLabel(QStringLiteral("0"), this)),
      current_watchdog_lbl_(new QLabel(QStringLiteral("—"), this)),
      history_(new QListWidget(this)),
      clear_btn_(new QPushButton(tr("Limpar histórico"), this)),
      sparkline_bytes_(new Sparkline(this)),
      sparkline_retries_(new Sparkline(this)) {

    auto* layout = new QVBoxLayout(this);

    auto* cur_box = new QGroupBox(tr("Estado atual"), this);
    auto* cur_form = new QFormLayout(cur_box);
    cur_form->addRow(tr("Bytes em trânsito:"), current_bytes_lbl_);
    cur_form->addRow(tr("Status PJL:"), current_code_lbl_);
    cur_form->addRow(tr("Backpressure retries:"), current_retries_lbl_);
    cur_form->addRow(tr("Watchdog (s restantes):"), current_watchdog_lbl_);
    layout->addWidget(cur_box);

    // E10.2.2: sparklines visuais para bytes e retries.
    auto* spark_box = new QGroupBox(tr("Tendência (últimos 120 eventos)"), this);
    auto* spark_form = new QFormLayout(spark_box);
    spark_form->addRow(tr("Bytes em trânsito:"), sparkline_bytes_);
    spark_form->addRow(tr("Backpressure retries:"), sparkline_retries_);
    layout->addWidget(spark_box);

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

    sparkline_bytes_->push(bytes_in_flight);
    sparkline_retries_->push(retries);

    history_->addItem(json_text);
    constexpr int MAX_HIST = 500;
    while (history_->count() > MAX_HIST) {
        delete history_->takeItem(0);
    }
    history_->scrollToBottom();
}

void PressureTab::clear_history() {
    history_->clear();
    sparkline_bytes_->clear();
    sparkline_retries_->clear();
}
