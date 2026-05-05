#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QString>
#include "MainWindow.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QFile qss(":/temas/breeze/breeze.qss");
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
    }
    QIcon::setFallbackThemeName("breeze-embarcado");

    MainWindow window;
    window.show();
    return app.exec();
}
