#include "VistaMain.hpp"
#include "ui_VistaMain.h"
#include "UiResponsive.hpp"
#include <QBoxLayout>
#include <QGraphicsDropShadowEffect>
#include <QPixmap>
#include <QResizeEvent>
#include <QColor>
#include <QLabel>


VistaMain::VistaMain(QWidget* parent) : QWidget(parent), ui(new Ui::VistaMain) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    setMinimumWidth(0);

    // Evita que textos largos sin envolver empujen el ancho de la vista.
    ui->badgeSistema->setWordWrap(true);
    ui->badgeSistema->setMinimumWidth(0);
    ui->pillBadge->setMinimumWidth(0);
    ui->tituloMarca->setWordWrap(true);
    ui->subtituloMain->setMinimumWidth(0);
    ui->descripcionMain->setMinimumWidth(0);
    ui->tarjetaEmergencia->setMinimumWidth(0);
    ui->tarjetaCentro->setMinimumWidth(0);

    // 1. Imagen de fondo semitransparente 
    auto* lblFondo = new QLabel(this);
    lblFondo->setObjectName("lblFondoMain");
    UiResponsive::configurarFondoEscalado(lblFondo, ":/resources/fondo.png");

    auto* opacidadFondo = new QGraphicsOpacityEffect(this);
    opacidadFondo->setOpacity(0.25);
    lblFondo->setGraphicsEffect(opacidadFondo);
    lblFondo->setGeometry(rect());
    UiResponsive::actualizarFondoEscalado(lblFondo);
    lblFondo->lower();

    // 2. Íconos de cabecera y tarjetas
    auto cargarIcono = [](QLabel* lbl, const QString& ruta, int tam) {
        QPixmap pix(ruta);
        if (!pix.isNull()) {
            lbl->setAlignment(Qt::AlignCenter);
            lbl->setPixmap(pix.scaled(tam, tam, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    };

    cargarIcono(ui->lblIconoCorazon,  ":/resources/icono_corazon.png",  16);
    cargarIcono(ui->lblIconoLogo,     ":/resources/csalud.png",     26);
    cargarIcono(ui->lblIconoAlerta,   ":/resources/icono_alerta.png",   24);
    cargarIcono(ui->lblIconoHospital, ":/resources/icono_hospital.png", 24);

    // 3. Sombra suave en las dos tarjetas
    auto aplicarSombra = [this](QWidget* tarjeta) {
        auto* sombra = new QGraphicsDropShadowEffect(this);
        sombra->setBlurRadius(24);
        sombra->setOffset(0, 6);
        sombra->setColor(QColor(15, 23, 42, 22));
        tarjeta->setGraphicsEffect(sombra);
    };
    aplicarSombra(ui->tarjetaEmergencia);
    aplicarSombra(ui->tarjetaCentro);

    connect(ui->BotonEmergencia, &QPushButton::clicked, this, &VistaMain::pacienteClicked);
    connect(ui->BotonCentroSalud, &QPushButton::clicked, this, &VistaMain::centroClicked);
}

VistaMain::~VistaMain() {
    delete ui;
}

void VistaMain::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (auto* lblFondo = findChild<QLabel*>("lblFondoMain")) {
        lblFondo->setGeometry(rect());
        UiResponsive::actualizarFondoEscalado(lblFondo);
        lblFondo->lower();
    }
    const bool esMovil = width() < 768;
    if (auto* principal = layout()) {
        principal->setContentsMargins(esMovil ? 16 : 40, esMovil ? 16 : 28,
                                      esMovil ? 16 : 40, esMovil ? 16 : 28);
    }
    ui->layoutBotones->setSpacing(esMovil ? 14 : 24);
    ui->layoutBotones->setDirection(esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
}