#ifndef PRESSURE_TAB_HPP
#define PRESSURE_TAB_HPP

#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QString>
#include <QTimer>
#include <QWidget>

// Aba "Pressão USB" (E10.2.2): consome eventos UsbPressureEvent
// emitidos pelo daemon via TelemetryServer (Unix socket /tmp/brhll1222.sock).
// Mostra histórico simples + valor atual.
//
// Implementação minimalista (sem QtCharts): list view dos últimos N
// eventos JSON parseados manualmente.
class PressureTab : public QWidget {
    Q_OBJECT
public:
    explicit PressureTab(QString socket_path = QStringLiteral("/tmp/brhll1222.sock"),
                         QWidget* parent = nullptr);

public slots:
    void on_event(const QString& json);
    void clear_history();

private:
    QString socket_path_;

    QLabel* current_bytes_lbl_;
    QLabel* current_code_lbl_;
    QLabel* current_retries_lbl_;
    QLabel* current_watchdog_lbl_;
    QListWidget* history_;
    QPushButton* clear_btn_;

    QTimer* fake_timer_ = nullptr;  // gerador de eventos sintéticos quando
                                     // socket não estiver disponível
};

#endif  // PRESSURE_TAB_HPP
