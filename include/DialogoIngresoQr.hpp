#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCamera>
#include <QMediaCaptureSession>
#include <QImageCapture>
#include <QImage>
#include <QTimer>
#include "QrScannerWidget.hpp"

class QFormLayout;
class QResizeEvent;

class DialogoIngresoQr : public QDialog {
    Q_OBJECT
public:
    explicit DialogoIngresoQr(QWidget* parent = nullptr);
    QString cedula() const;
    QString nombre() const;
    QString apellido() const;

protected:
    void resizeEvent(QResizeEvent* event) override;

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
    QWidget* contenedorVideo = nullptr;
    QImage ultimaVistaPrevia;
    QrScannerWidget* scanner;
    
    QCamera* camera;
    QMediaCaptureSession* captureSession;
    QImageCapture* imageCapture;
    QTimer* captureTimer;
    bool qrLeido;

    void configurarCamara();
    void mostrarVistaPrevia(const QImage& imagen);
    void procesarDatosQr(const QString& data);
};
