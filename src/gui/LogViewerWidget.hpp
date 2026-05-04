#ifndef LOG_VIEWER_WIDGET_HPP
#define LOG_VIEWER_WIDGET_HPP

#include <QWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QTimer>
#include <QFile>
#include <QTextStream>

class LogViewerWidget : public QWidget {
    Q_OBJECT
public:
    explicit LogViewerWidget(const QString& logFile, QWidget* parent = nullptr) 
        : QWidget(parent), logPath(logFile) {
        auto* layout = new QVBoxLayout(this);
        logDisplay = new QTextEdit(this);
        logDisplay->setReadOnly(true);
        layout->addWidget(logDisplay);

        auto* timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &LogViewerWidget::refreshLogs);
        timer->start(2000);
    }

private slots:
    void refreshLogs() {
        QFile file(logPath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            logDisplay->setPlainText(in.readAll());
        }
    }

private:
    QString logPath;
    QTextEdit* logDisplay;
};

#endif
