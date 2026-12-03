#include "VistaMain.hpp"
#include "ui_VistaMain.h"

#include <QBoxLayout>
#include <QPushButton>
#include <QResizeEvent>
#include <QSizePolicy>

VistaMain::VistaMain(QWidget* parent) : QWidget(parent), ui(new Ui::VistaMain) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    for (auto* boton : findChildren<QPushButton*>()) {
        boton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    connect(ui->BotonEmergencia, &QPushButton::clicked, this, &VistaMain::pacienteClicked);
    connect(ui->BotonCentroSalud, &QPushButton::clicked, this, &VistaMain::centroClicked);
}

void VistaMain::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);

    const bool esMovil = width() < 680;
    const QBoxLayout::Direction direccion =
        esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    const int margen = esMovil ? 16 : 36;

    ui->layoutBotones->setDirection(direccion);
    ui->layoutBotones->setSpacing(esMovil ? 14 : 20);
    ui->layoutBranding->setDirection(direccion);
    ui->layoutBranding->setSpacing(esMovil ? 8 : 12);

    ui->layoutPrincipal->setContentsMargins(margen, esMovil ? 16 : 28, margen, esMovil ? 16 : 28);
    ui->layoutPrincipal->setSpacing(esMovil ? 14 : 20);

    const int margenTarjeta = esMovil ? 16 : 22;
    for (auto* layoutTarjeta : {ui->layoutTarjetaEmergencia, ui->layoutTarjetaCentro}) {
        layoutTarjeta->setContentsMargins(margenTarjeta, margenTarjeta, margenTarjeta, margenTarjeta);
    }
}

VistaMain::~VistaMain() { delete ui; }
