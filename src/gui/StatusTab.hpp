#ifndef STATUS_TAB_HPP
#define STATUS_TAB_HPP

#include "../domain/interface/IPrinterStatus.hpp"

#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

#include <memory>

// Aba "Diagnóstico" (E14.2.3): poll periódico de IPrinterStatus, exibe
// CODE/DISPLAY/PAGECOUNT/online/supplies em widgets Qt. Aceita
// IPrinterStatus injetado para testes (mock) ou compose com
// BackchannelReader real em produção.
class StatusTab : public QWidget {
    Q_OBJECT
public:
    explicit StatusTab(std::unique_ptr<IPrinterStatus> status,
                       int poll_interval_ms = 5000,
                       QWidget* parent = nullptr);
    ~StatusTab() override;

    StatusTab(const StatusTab&) = delete;
    StatusTab& operator=(const StatusTab&) = delete;
    StatusTab(StatusTab&&) = delete;
    StatusTab& operator=(StatusTab&&) = delete;

public slots:
    void refresh();
    void set_polling(bool on);

private:
    std::unique_ptr<IPrinterStatus> status_;
    QTimer* timer_;

    QLabel* code_lbl_;
    QLabel* display_lbl_;
    QLabel* online_lbl_;
    QLabel* page_count_lbl_;
    QLabel* model_lbl_;
    QLabel* serial_lbl_;
    QLabel* firmware_lbl_;
    QProgressBar* toner_bar_;
    QProgressBar* drum_bar_;
    QLabel* coverage_lbl_;
    QLabel* jam_count_lbl_;
    QLabel* next_care_lbl_;
    QPushButton* refresh_btn_;
    QPushButton* toggle_poll_btn_;
};

#endif  // STATUS_TAB_HPP
