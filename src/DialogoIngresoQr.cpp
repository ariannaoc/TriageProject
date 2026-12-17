#include "DialogoIngresoQr.hpp"
#include "UiResponsive.hpp"

#include <QCoreApplication>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QIcon>
#include <QMessageBox>
#ifdef Q_OS_ANDROID
#include <QPermissions>
#endif
#include <QResizeEvent>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QPixmap>
#include <QSizePolicy>

#include <QMediaDevices>

DialogoIngresoQr::DialogoIngresoQr(QWidget* parent) 
    : QDialog(parent), camera(nullptr), captureSession(nullptr), imageCapture(nullptr), captureTimer(nullptr), qrLeido(false) {
    setWindowTitle("Ingreso de Paciente");
    setMinimumSize(0, 0);
    setSizeGripEnabled(true);

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(12, 12, 12, 12);
    layoutPrincipal->setSpacing(10);

    auto* scrollContenido = new QScrollArea(this);
    scrollContenido->setObjectName("scrollIngresoQr");
    scrollContenido->setWidgetResizable(true);
    scrollContenido->setFrameShape(QFrame::NoFrame);
    UiResponsive::configurarScroll(scrollContenido, UiResponsive::esModoMovil(this));

    auto* contenido = new QWidget();
    contenido->setObjectName("contenidoIngresoQr");
    auto* layout = new QVBoxLayout(contenido);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    // 1. Cámara (contenedor acotado + visor con tamaño ignorado)
    contenedorVideo = new QFrame(contenido);
    contenedorVideo->setObjectName("contenedorVideoQr");
    contenedorVideo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    contenedorVideo->setFixedHeight(UiResponsive::esModoMovil(this) ? 200 : 260);
    auto* layoutVideo = new QVBoxLayout(contenedorVideo);
    layoutVideo->setContentsMargins(0, 0, 0, 0);

    videoLabel = new QLabel("Iniciando cámara...", contenedorVideo);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    videoLabel->setScaledContents(false);
    videoLabel->setStyleSheet("background-color: #1E293B; color: white; border-radius: 10px; border: 2px solid #18B5A7;");
    layoutVideo->addWidget(videoLabel);
    layout->addWidget(contenedorVideo);

    // 2. Botón Foto (Fallback)
    btnEscanearFoto = new QPushButton("Cargar desde foto", contenido);
    btnEscanearFoto->setIcon(QIcon(":/resources/scan_icon.png"));
    btnEscanearFoto->setIconSize(QSize(18, 18));
    btnEscanearFoto->setStyleSheet("padding: 8px; font-weight: bold; background-color: #E2E8F0; border-radius: 6px;");
    connect(btnEscanearFoto, &QPushButton::clicked, this, &DialogoIngresoQr::seleccionarImagenQr);
    layout->addWidget(btnEscanearFoto);

    // 3. Formulario
    auto* form = new QFormLayout();
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    txtCedula = new QLineEdit(contenido);
    txtNombre = new QLineEdit(contenido);
    txtApellido = new QLineEdit(contenido);
    
    txtNombre->setReadOnly(true);
    txtApellido->setReadOnly(true);

    form->addRow("Cédula:", txtCedula);
    form->addRow("Nombre:", txtNombre);
    form->addRow("Apellido:", txtApellido);
    layout->addLayout(form);

    // 4. Info Clínica
    lblInfoClinica = new QLabel(contenido);
    lblInfoClinica->setWordWrap(true);
    lblInfoClinica->setStyleSheet("background-color: #D1FAE5; color: #065F46; padding: 10px; border-radius: 6px; font-weight: bold;");
    lblInfoClinica->hide();
    layout->addWidget(lblInfoClinica);

    scrollContenido->setWidget(contenido);
    layoutPrincipal->addWidget(scrollContenido, 1);

    // 5. Botón Aceptar (fijo, fuera del scroll)
    btnAceptar = new QPushButton("Ingresar al Centro (Escanee el QR primero)", this);
    btnAceptar->setEnabled(false);
    btnAceptar->setStyleSheet("background-color: #9CA3AF; color: white; font-weight: bold; padding: 10px; border-radius: 6px;");
    connect(btnAceptar, &QPushButton::clicked, this, &DialogoIngresoQr::validarYaceptar);
    layoutPrincipal->addWidget(btnAceptar);

    scanner = new QrScannerWidget(this);

    // En Android el permiso de cámara se solicita antes de abrir el dispositivo.
#ifdef Q_OS_ANDROID
    QCoreApplication* app = QCoreApplication::instance();
    if (app != nullptr) {
        app->requestPermission(QCameraPermission(), this,
                               [this](const QPermission& permiso) {
                                   if (permiso.status() == Qt::PermissionStatus::Granted) {
                                       configurarCamara();
                                   } else {
                                       videoLabel->setText(
                                           "Permiso de cámara denegado.\n"
                                           "Use 'Cargar desde foto'.");
                                   }
                               });
    }
#else
    configurarCamara();
#endif

    UiResponsive::ajustarDialogo(this, QSize(440, 680), parent);
}

void DialogoIngresoQr::configurarCamara() {
    QList<QCameraDevice> cameras = QMediaDevices::videoInputs();
    if (cameras.isEmpty()) {
        videoLabel->setText("No se detectó cámara.\nUse 'Cargar desde foto'.");
        return;
    }

    camera = new QCamera(cameras.first(), this);
    captureSession = new QMediaCaptureSession(this);
    captureSession->setCamera(camera);

    imageCapture = new QImageCapture(this);
    captureSession->setImageCapture(imageCapture);

    // Conectar la señal que se emite cada vez que se toma una foto
    connect(imageCapture, &QImageCapture::imageCaptured, this, [this](int id, const QImage& preview) {
        Q_UNUSED(id)
        if (qrLeido) return;

        mostrarVistaPrevia(preview);

        const QString datos = scanner->scanImage(preview);
        if (!datos.isEmpty()) {
            procesarDatosQr(datos);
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
}

void DialogoIngresoQr::mostrarVistaPrevia(const QImage& imagen) {
    ultimaVistaPrevia = imagen;
    if (videoLabel == nullptr || imagen.isNull()) {
        return;
    }
    QSize destino = videoLabel->contentsRect().size();
    if (destino.isEmpty()) {
        destino = videoLabel->size();
    }
    if (destino.isEmpty()) {
        return;
    }
    videoLabel->setPixmap(QPixmap::fromImage(imagen).scaled(
        destino, Qt::KeepAspectRatio, Qt::SmoothTransformation));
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

void DialogoIngresoQr::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);

    const bool movil = UiResponsive::esModoMovil(this);
    if (auto* scroll = findChild<QScrollArea*>("scrollIngresoQr")) {
        UiResponsive::configurarScroll(scroll, movil);
    }
    if (auto* form = findChild<QFormLayout*>()) {
        form->setRowWrapPolicy(movil ? QFormLayout::WrapAllRows
                                     : QFormLayout::DontWrapRows);
    }
    if (auto* contenedor = findChild<QWidget*>("contenedorVideoQr")) {
        contenedor->setFixedHeight(movil ? 200 : 260);
    }
    if (!ultimaVistaPrevia.isNull()) {
        mostrarVistaPrevia(ultimaVistaPrevia);
    }
}

QString DialogoIngresoQr::cedula() const { return txtCedula->text().trimmed(); }
QString DialogoIngresoQr::nombre() const { return txtNombre->text().trimmed(); }
QString DialogoIngresoQr::apellido() const { return txtApellido->text().trimmed(); }
