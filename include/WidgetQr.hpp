#pragma once
#include <QWidget>
#include <QLabel>
#include <QNetworkAccessManager>

class WidgetQr : public QWidget {
    Q_OBJECT
public:
    explicit WidgetQr(QWidget* parent = nullptr);
    void generarQr(const QString& cedula, int nivelTriaje, int centroId);

private:
    QLabel* lblImagen;
    QLabel* lblTexto;
    QNetworkAccessManager* manager;
};
