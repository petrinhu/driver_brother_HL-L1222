#ifndef LOG_VIEWER_WIDGET_HPP
#define LOG_VIEWER_WIDGET_HPP

#include <QWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QFileSystemWatcher>
#include <QFile>
#include <QFileInfo>
#include <QDir>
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

        watcher = new QFileSystemWatcher(this);
        connect(watcher, &QFileSystemWatcher::fileChanged,
                this, &LogViewerWidget::refreshLogs);
        connect(watcher, &QFileSystemWatcher::directoryChanged,
                this, &LogViewerWidget::onDirectoryChanged);

        watcher->addPath(QFileInfo(logPath).absolutePath());
        if (QFile::exists(logPath)) {
            watcher->addPath(logPath);
        }
        refreshLogs();
    }

private slots:
    void refreshLogs() {
        QFile file(logPath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            logDisplay->setPlainText(in.readAll());
        }
        if (QFile::exists(logPath) && !watcher->files().contains(logPath)) {
            watcher->addPath(logPath);
        }
    }

    void onDirectoryChanged(const QString&) {
        if (QFile::exists(logPath) && !watcher->files().contains(logPath)) {
            watcher->addPath(logPath);
            refreshLogs();
        }
    }

private:
    QString logPath;
    QTextEdit* logDisplay;
    QFileSystemWatcher* watcher;
};

#endif
