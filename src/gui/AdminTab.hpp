#ifndef ADMIN_TAB_HPP
#define ADMIN_TAB_HPP

#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QWidget>

#include <string>

// Aba "Configuração" (E11.3.2): widgets para AUTOSLEEP, ECONOMODE, HQMMODE,
// PAPER, MEDIA, TRAY. Botão Apply gera BrotherAdminJob bytes e escreve em
// device_path_ (default /dev/usb/lp0; configurável via UsbDiscovery).
class AdminTab : public QWidget {
    Q_OBJECT
public:
    explicit AdminTab(std::string device_path = "/dev/usb/lp0",
                      QWidget* parent = nullptr);

public slots:
    void apply();

private:
    std::string device_path_;

    QSpinBox* sleep_spin_;
    QCheckBox* persist_chk_;
    QCheckBox* economode_chk_;
    QCheckBox* hqmmode_chk_;
    QComboBox* paper_combo_;
    QComboBox* media_combo_;
    QComboBox* tray_combo_;
    QSpinBox* copies_spin_;
    QLineEdit* device_edit_;
    QPushButton* apply_btn_;
    QPushButton* reset_btn_;
    QTextEdit* preview_;
};

#endif  // ADMIN_TAB_HPP
