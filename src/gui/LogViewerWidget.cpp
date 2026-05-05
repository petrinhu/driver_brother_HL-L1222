#include "LogViewerWidget.hpp"

#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QTextEdit>
#include <QTextStream>
#include <QVBoxLayout>

LogViewerWidget::LogViewerWidget(const QString& logFile, QWidget* parent)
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

void LogViewerWidget::refreshLogs() {
    QFile file(logPath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        logDisplay->setPlainText(in.readAll());
    }
    if (QFile::exists(logPath) && !watcher->files().contains(logPath)) {
        watcher->addPath(logPath);
    }
}

void LogViewerWidget::onDirectoryChanged(const QString& /*path*/) {
    if (QFile::exists(logPath) && !watcher->files().contains(logPath)) {
        watcher->addPath(logPath);
        refreshLogs();
    }
}
