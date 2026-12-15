#include "DialogoIngresoPaciente.hpp"
#include "UiResponsive.hpp"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QResizeEvent>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
QString soloDigitos(const QString& texto) {
    QString limpio;
    limpio.reserve(texto.size());
    for (const QChar caracter : texto) {
        if (caracter.isDigit()) {
            limpio.append(caracter);
        }
    }
    return limpio;
}
}

DialogoIngresoPaciente::DialogoIngresoPaciente(const QString& cedula,
                                               const QString& nombre,
                                               const QString& apellido,
                                               QWidget* parent)
    : QDialog(parent),
      campoCedula(nullptr),
      campoNombre(nullptr),
      campoApellido(nullptr) {
    setObjectName("dialogoIngreso");
    setWindowTitle("Confirmar ingreso de paciente");
    setModal(true);
    setMinimumSize(0, 0);
    setSizeGripEnabled(true);

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(12, 12, 12, 12);
    layoutPrincipal->setSpacing(10);

    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("scrollIngresoPaciente");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    UiResponsive::configurarScroll(scroll, UiResponsive::esModoMovil(this));

    auto* contenido = new QWidget();
    auto* layoutContenido = new QVBoxLayout(contenido);
    layoutContenido->setContentsMargins(0, 0, 0, 0);
    layoutContenido->setSpacing(14);

    auto* titulo = new QLabel("Ingreso de paciente", contenido);
    titulo->setObjectName("tituloFormulario");
    auto* subtitulo = new QLabel(
        "Verifica o corrige los datos antes de confirmar el ingreso en el centro.", contenido);
    subtitulo->setObjectName("subtituloLogin");
    subtitulo->setWordWrap(true);
    layoutContenido->addWidget(titulo);
    layoutContenido->addWidget(subtitulo);

    auto* formulario = new QFormLayout();
    formulario->setSpacing(12);
    formulario->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    formulario->setRowWrapPolicy(QFormLayout::DontWrapRows);

    // La cédula solo admite dígitos; si venía con prefijo (por ejemplo
    // "V-28456123") se conservan únicamente los dígitos.
    campoCedula = new QLineEdit(soloDigitos(cedula), contenido);
    campoCedula->setPlaceholderText("099999999");
    campoCedula->setValidator(new QRegularExpressionValidator(
        QRegularExpression("^[0-9]+$"), campoCedula));

    campoNombre = new QLineEdit(nombre, contenido);
    campoNombre->setPlaceholderText("Nombre");

    campoApellido = new QLineEdit(apellido, contenido);
    campoApellido->setPlaceholderText("Apellido");

    formulario->addRow("Cédula", campoCedula);
    formulario->addRow("Nombre", campoNombre);
    formulario->addRow("Apellido", campoApellido);
    layoutContenido->addLayout(formulario);

    scroll->setWidget(contenido);
    layoutPrincipal->addWidget(scroll, 1);

    auto* botones = new QHBoxLayout();
    botones->setSpacing(12);
    auto* btnCancelar = new QPushButton("Cancelar", this);
    auto* btnConfirmar = new QPushButton("Confirmar Ingreso", this);
    btnConfirmar->setProperty("primario", true);
    btnConfirmar->setDefault(true);
    botones->addStretch(1);
    botones->addWidget(btnCancelar);
    botones->addWidget(btnConfirmar);
    layoutPrincipal->addLayout(botones);

    connect(btnCancelar, &QPushButton::clicked, this, &QDialog::reject);
    connect(btnConfirmar, &QPushButton::clicked, this, &DialogoIngresoPaciente::accept);

    UiResponsive::ajustarDialogo(this, QSize(440, 360), parent);
    campoCedula->setFocus();
}

void DialogoIngresoPaciente::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);

    const bool movil = UiResponsive::esModoMovil(this);
    if (auto* scroll = findChild<QScrollArea*>("scrollIngresoPaciente")) {
        UiResponsive::configurarScroll(scroll, movil);
    }
    if (auto* formulario = findChild<QFormLayout*>()) {
        formulario->setRowWrapPolicy(movil ? QFormLayout::WrapAllRows
                                           : QFormLayout::DontWrapRows);
    }
}

QString DialogoIngresoPaciente::cedula() const {
    return campoCedula->text().trimmed();
}

QString DialogoIngresoPaciente::nombre() const {
    return campoNombre->text().trimmed();
}

QString DialogoIngresoPaciente::apellido() const {
    return campoApellido->text().trimmed();
}

void DialogoIngresoPaciente::accept() {
    if (campoCedula->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Datos incompletos", "Ingresa la cédula del paciente.");
        campoCedula->setFocus();
        return;
    }
    if (campoNombre->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Datos incompletos", "Ingresa el nombre del paciente.");
        campoNombre->setFocus();
        return;
    }
    QDialog::accept();
}
