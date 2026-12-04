#include "DialogoIngresoPaciente.hpp"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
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
    setMinimumWidth(440);

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(24, 24, 24, 24);
    layoutPrincipal->setSpacing(16);

    auto* titulo = new QLabel("Ingreso de paciente", this);
    titulo->setObjectName("tituloFormulario");
    auto* subtitulo = new QLabel(
        "Verifica o corrige los datos antes de confirmar el ingreso en el centro.", this);
    subtitulo->setObjectName("subtituloLogin");
    subtitulo->setWordWrap(true);
    layoutPrincipal->addWidget(titulo);
    layoutPrincipal->addWidget(subtitulo);

    auto* formulario = new QFormLayout();
    formulario->setSpacing(12);
    formulario->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    // La cédula solo admite dígitos; si venía con prefijo (por ejemplo
    // "V-28456123") se conservan únicamente los dígitos.
    campoCedula = new QLineEdit(soloDigitos(cedula), this);
    campoCedula->setPlaceholderText("030680380");
    campoCedula->setValidator(new QRegularExpressionValidator(
        QRegularExpression("^[0-9]+$"), campoCedula));

    campoNombre = new QLineEdit(nombre, this);
    campoNombre->setPlaceholderText("Nombre");

    campoApellido = new QLineEdit(apellido, this);
    campoApellido->setPlaceholderText("Apellido");

    formulario->addRow("Cédula", campoCedula);
    formulario->addRow("Nombre", campoNombre);
    formulario->addRow("Apellido", campoApellido);
    layoutPrincipal->addLayout(formulario);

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

    campoCedula->setFocus();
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
