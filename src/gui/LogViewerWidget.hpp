#ifndef LOG_VIEWER_WIDGET_HPP
#define LOG_VIEWER_WIDGET_HPP

#include <QString>
#include <QWidget>

class QFileSystemWatcher;
class QTextEdit;

class LogViewerWidget : public QWidget {
    Q_OBJECT
public:
    explicit LogViewerWidget(const QString& logFile, QWidget* parent = nullptr);

private slots:
    void refreshLogs();
    void onDirectoryChanged(const QString& path);

private:  // NOLINT(readability-redundant-access-specifiers)
    QString logPath;
    QTextEdit* logDisplay;
    QFileSystemWatcher* watcher;
};

#endif
