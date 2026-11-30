#include <QApplication>
#include <QFile>
#include "MainWindow.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QFile tema(":/resources/styles/tema_claro.qss");
    if (tema.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(tema.readAll()));
    }

    MainWindow ventana;
    ventana.show();
    return app.exec();
}