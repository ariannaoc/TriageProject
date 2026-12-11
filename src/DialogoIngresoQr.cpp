#include "DialogoIngresoQr.hpp"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QMediaDevices>
#include <QImage>
#include <QDebug>
#include <zbar.h>

DialogoIngresoQr::DialogoIngresoQr(QWidget* parent) 
    : QDialog(parent), camera(nullptr), captureSession(nullptr), imageCapture(nullptr), captureTimer(nullptr), qrLeido(false) {
    setWindowTitle("Ingreso de Paciente");
    setMinimumSize(400, 650);

    auto* layout = new QVBoxLayout(this);

    // 1. Cámara (Label para mostrar las capturas)
    videoLabel = new QLabel("Iniciando cámara...", this);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setMinimumHeight(250);
    videoLabel->setStyleSheet("background-color: #1E293B; color: white; border-radius: 10px; border: 2px solid #18B5A7;");
    layout->addWidget(videoLabel);

    // 2. Botón Foto (Fallback)
    btnEscanearFoto = new QPushButton("📷 Cargar desde foto", this);
    btnEscanearFoto->setStyleSheet("padding: 8px; font-weight: bold; background-color: #E2E8F0; border-radius: 6px;");
    connect(btnEscanearFoto, &QPushButton::clicked, this, &DialogoIngresoQr::seleccionarImagenQr);
    layout->addWidget(btnEscanearFoto);

    // 3. Formulario
    auto* form = new QFormLayout();
    txtCedula = new QLineEdit(this);
    txtNombre = new QLineEdit(this);
    txtApellido = new QLineEdit(this);
    
    txtNombre->setReadOnly(true);
    txtApellido->setReadOnly(true);

    form->addRow("Cédula:", txtCedula);
    form->addRow("Nombre:", txtNombre);
    form->addRow("Apellido:", txtApellido);
    layout->addLayout(form);

    // 4. Info Clínica
    lblInfoClinica = new QLabel(this);
    lblInfoClinica->setWordWrap(true);
    lblInfoClinica->setStyleSheet("background-color: #D1FAE5; color: #065F46; padding: 10px; border-radius: 6px; font-weight: bold;");
    lblInfoClinica->hide();
    layout->addWidget(lblInfoClinica);

    // 5. Botón Aceptar
    btnAceptar = new QPushButton("Ingresar al Centro (Escanee el QR primero)", this);
    btnAceptar->setEnabled(false);
    btnAceptar->setStyleSheet("background-color: #9CA3AF; color: white; font-weight: bold; padding: 10px; border-radius: 6px;");
    connect(btnAceptar, &QPushButton::clicked, this, &DialogoIngresoQr::validarYaceptar);
    layout->addWidget(btnAceptar);

    scanner = new QrScannerWidget(this);

    // Iniciar Cámara con capturas periódicas (Evita el crash de WSL)
    QList<QCameraDevice> cameras = QMediaDevices::videoInputs();
    if (!cameras.isEmpty()) {
        camera = new QCamera(cameras.first(), this);
        captureSession = new QMediaCaptureSession(this);
        captureSession->setCamera(camera);
        
        imageCapture = new QImageCapture(this);
        captureSession->setImageCapture(imageCapture);

        // Conectar la señal que se emite cada vez que se toma una foto
        connect(imageCapture, &QImageCapture::imageCaptured, this, [this](int id, const QImage& preview) {
            if (qrLeido) return;

            // Mostrar la foto en el label
            videoLabel->setPixmap(QPixmap::fromImage(preview).scaled(videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

            // Procesar con ZBar de forma segura
            QImage gray = preview.convertToFormat(QImage::Format_Grayscale8);
            if (gray.isNull() || gray.width() == 0 || gray.height() == 0 || !gray.bits()) return;

            zbar::ImageScanner zScanner;
            zScanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);
            zbar::Image zbarImage(gray.width(), gray.height(), "Y800", gray.bits(), gray.sizeInBytes());
            
            if (zScanner.scan(zbarImage) > 0) {
                for (zbar::Image::SymbolIterator symbol = zbarImage.symbol_begin(); symbol != zbarImage.symbol_end(); ++symbol) {
                    if (symbol->get_type() == zbar::ZBAR_QRCODE) {
                        procesarDatosQr(QString::fromStdString(symbol->get_data()));
                    }
                }
            }
        });

        // Temporizador que toma una foto cada 500ms
        captureTimer = new QTimer(this);
        connect(captureTimer, &QTimer::timeout, this, [this]() {
            if (!qrLeido && camera->isActive()) {
                imageCapture->capture();
            }
        });

        camera->start();
        captureTimer->start(500);
    } else {
        videoLabel->setText("No se detectó cámara.\nUse 'Cargar desde foto'.");
    }
}

void DialogoIngresoQr::procesarDatosQr(const QString& data) {
    // Si el texto tiene los emojis, significa que usa el formato legible nuevo
    if (data.contains("PACIENTE TRIAGEME")) {
        QString nombre = "N/A";
        QString apellido = "N/A";
        QString edad = "N/A";
        QString nivel = "N/A";
        QString area = "N/A";
        QString sintomas = "N/A";
        QString factores = "N/A";

        // Parsear línea por línea usando los prefijos
        for (const QString& linea : data.split("\n")) {
            if (linea.contains("Nombre:")) nombre = linea.split(":").last().trimmed();
            else if (linea.contains("Apellido:")) apellido = linea.split(":").last().trimmed();
            else if (linea.contains("Edad:")) edad = linea.split(":").last().trimmed();
            else if (linea.contains("Nivel:")) nivel = linea.split(":").last().trimmed();
            else if (linea.contains("Área:")) area = linea.split(":").last().trimmed();
            else if (linea.contains("Síntomas:")) sintomas = linea.split(":").last().trimmed();
            else if (linea.contains("Factores:")) factores = linea.split(":").last().trimmed();
        }

        txtNombre->setText(nombre);
        txtApellido->setText(apellido);

        lblInfoClinica->setText(QString("📋 <b>Resumen Clínico:</b><br>"
                                        "Edad: %1 | Nivel: %2<br>"
                                        "Síntomas: %3<br>"
                                        "Factores: %4")
                                .arg(edad, nivel, sintomas, factores));
        lblInfoClinica->show();
        
        txtNombre->setReadOnly(false);
        txtApellido->setReadOnly(false);
        txtCedula->setFocus(); 
        
        btnAceptar->setEnabled(true);
        btnAceptar->setText("Ingresar al Centro");
        btnAceptar->setStyleSheet("background-color: #18B5A7; color: white; font-weight: bold; padding: 10px; border-radius: 6px;");
        
        qrLeido = true;
        if (camera) camera->stop();
        if (captureTimer) captureTimer->stop();
        videoLabel->setText("✅ QR Leído Correctamente");
    } else {
        QMessageBox::warning(this, "QR Inválido", "El código QR no pertenece a TriageMe o está dañado.");
    }
}

void DialogoIngresoQr::seleccionarImagenQr() {
    QString filePath = QFileDialog::getOpenFileName(this, "Seleccionar imagen", "", "Imágenes (*.png *.jpg *.jpeg *.bmp)");
    if (filePath.isEmpty()) return;
    
    QString data = scanner->scanFromFile(filePath);
    if (data.isEmpty()) {
        QMessageBox::warning(this, "Error", "No se pudo leer el código QR en la imagen.");
        return;
    }
    procesarDatosQr(data);
}

void DialogoIngresoQr::validarYaceptar() {
    if (!qrLeido) {
        QMessageBox::warning(this, "Atención", "Debe escanear el código QR del paciente antes de ingresarlo.");
        return;
    }
    if (txtCedula->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Falta Cédula", "Por favor, ingrese el número de cédula para completar el ingreso.");
        return;
    }
    accept();
}

QString DialogoIngresoQr::cedula() const { return txtCedula->text().trimmed(); }
QString DialogoIngresoQr::nombre() const { return txtNombre->text().trimmed(); }
QString DialogoIngresoQr::apellido() const { return txtApellido->text().trimmed(); }
