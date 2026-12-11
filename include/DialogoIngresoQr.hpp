#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCamera>
#include <QMediaCaptureSession>
#include <QImageCapture>
#include <QTimer>
#include "QrScannerWidget.hpp"

class DialogoIngresoQr : public QDialog {
    Q_OBJECT
public:
    explicit DialogoIngresoQr(QWidget* parent = nullptr);
    QString cedula() const;
    QString nombre() const;
    QString apellido() const;

private slots:
    void seleccionarImagenQr();
    void validarYaceptar();

private:
    QLineEdit* txtCedula;
    QLineEdit* txtNombre;
    QLineEdit* txtApellido;
    QLabel* lblInfoClinica;
    QPushButton* btnEscanearFoto;
    QPushButton* btnAceptar;
    QLabel* videoLabel;
    QrScannerWidget* scanner;
    
    QCamera* camera;
    QMediaCaptureSession* captureSession;
    QImageCapture* imageCapture;
    QTimer* captureTimer;
    bool qrLeido;

    void procesarDatosQr(const QString& data);
};
