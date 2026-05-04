#ifndef TELEMETRY_CLIENT_HPP
#define TELEMETRY_CLIENT_HPP

#include <QObject>
#include <QLocalSocket>

class TelemetryClient : public QObject {
    Q_OBJECT
public:
    explicit TelemetryClient(const QString& socketPath, QObject* parent = nullptr) 
        : QObject(parent) {
        socket.connectToServer(socketPath);
        connect(&socket, &QLocalSocket::readyRead, this, &TelemetryClient::onReadyRead);
    }

signals:
    void statusReceived(QString status);

private slots:
    void onReadyRead() {
        QByteArray data = socket.readAll();
        emit statusReceived(QString::fromUtf8(data));
    }

private:
    QLocalSocket socket;
};

#endif
