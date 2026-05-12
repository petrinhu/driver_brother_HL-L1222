#ifndef STATUS_TAB_HPP
#define STATUS_TAB_HPP

#include "../domain/interface/IPrinterStatus.hpp"

#include <QFrame>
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
    QTimer* blink_timer_;
    bool blink_phase_ = false;

    // LEDs imitando o painel físico da HL-L1222.
    QFrame* led_green_;
    QFrame* led_orange_;
    QLabel* led_state_lbl_;

    enum class LedState : std::uint8_t {
        Off, GreenSteady, GreenBlink, OrangeSteady, OrangeBlink, BothDim
    };
    LedState led_state_ = LedState::Off;
    void apply_led_state();

    // GUI-LEDS.3: contador de falhas consecutivas + flag de print ativo
    // pra preservar estado transitório "verde piscando" quando query falha
    // durante PRINTING. Sem isso, LEDs voltam a Off entre polls (sintoma
    // reportado em print real 2026-05-06).
    int consecutive_failures_ = 0;
    bool last_known_printing_ = false;

    // Resultado da query async; callback no Qt main thread atualiza UI.
    struct StatusSnapshot {
        StatusInfo info;
        PrinterIdentity identity;
        SupplyLevels supplies;
        MaintenanceAlerts alerts;
        // E23.3: campos extras descobertos via RE de BRAppDevKitQuery2.dll.
        FunctionCapability capability;
        MaintenanceInfo maintenance;
        ModelInfo model_extra;
        DeviceDateTime datetime;
    };
    void apply_snapshot(const StatusSnapshot& s);
    bool query_in_flight_ = false;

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

    // E23.3: novos labels.
    QLabel* cap_max_res_lbl_;
    QLabel* cap_engine_lbl_;
    QLabel* cap_features_lbl_;
    QLabel* mtn_total_pages_lbl_;
    QLabel* mtn_last_jam_place_lbl_;
    QLabel* mtn_next_drum_lbl_;
    QLabel* mtn_next_toner_lbl_;
    QLabel* mtn_next_pickup_lbl_;
    QLabel* model_region_lbl_;
    QLabel* model_lang_lbl_;
    QLabel* datetime_lbl_;

    LedState classify_leds(const StatusInfo& info) const;
};

#endif  // STATUS_TAB_HPP
