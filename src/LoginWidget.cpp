#include "LoginWidget.hpp"
#include "ApiClient.hpp"
#include <QButtonGroup>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QSpinBox>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QCryptographicHash>

#include <utility>
#include <vector>

#include "FlowLayout.hpp"

LoginWidget::LoginWidget(ApiClient* api, AVLTree<CredencialCentro>* repo, QWidget* parent)
    : QWidget(parent), api(api), repositorioCentros(repo), esperandoLogin(false) {
    configurarUI();

    connect(api, &ApiClient::loginOk, this, &LoginWidget::onLoginOk);
    connect(api, &ApiClient::requestStarted, this, [this](const QString& operation) {
        if (operation == "login") {
            esperandoLogin = true;
            setLoginLoading(true);
        }
    });
    connect(api, &ApiClient::failed, this, &LoginWidget::onRequestFailed);
    connect(api, &ApiClient::requestFinished, this, &LoginWidget::onRequestFinished);
}

void LoginWidget::configurarUI() {
    setObjectName("LoginWidget");
    setAttribute(Qt::WA_StyledBackground, true);

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(40, 24, 40, 24);
    layoutPrincipal->setSpacing(14);

    auto* titulo = new QLabel("Módulo Centro de Salud — Autenticación", this);
    titulo->setObjectName("tituloLogin");
    titulo->setAlignment(Qt::AlignCenter);
    titulo->setWordWrap(true);

    auto* subtitulo = new QLabel("Acceso exclusivo para personal autorizado de la Red Asistencial de Mérida", this);
    subtitulo->setObjectName("subtituloLogin");
    subtitulo->setAlignment(Qt::AlignCenter);
    subtitulo->setWordWrap(true);

    pestanasAuth = new QTabWidget(this);

    auto* tabLogin = new QWidget(this);
    auto* layoutLogin = new QVBoxLayout(tabLogin);
    auto* formLogin = new QFormLayout();
    formLogin->setSpacing(10);

    inputLoginUser = new QLineEdit(this);
    inputLoginUser->setPlaceholderText("Ej: Iahula, Sorjuana, El llano");
    inputLoginPass = new QLineEdit(this);
    inputLoginPass->setEchoMode(QLineEdit::Password);
    inputLoginPass->setPlaceholderText("Ingrese su contraseña");

    formLogin->addRow("Usuario del Centro:", inputLoginUser);
    formLogin->addRow("Contraseña:", inputLoginPass);

    btnEntrar = new QPushButton("Iniciar Sesión", this);
    btnEntrar->setProperty("primario", true);
    btnEntrar->setCursor(Qt::PointingHandCursor);

    auto* notaPrueba = new QLabel("Usuario API de prueba: <b>iahula_admin</b> | Contraseña: <b>admin123</b>", this);
    notaPrueba->setObjectName("notaLogin");
    notaPrueba->setWordWrap(true);

    lblEstadoLogin = new QLabel("", this);
    lblEstadoLogin->setObjectName("estadoLogin");
    lblEstadoLogin->setAlignment(Qt::AlignCenter);
    lblEstadoLogin->setWordWrap(true);

    layoutLogin->addSpacing(12);
    layoutLogin->addLayout(formLogin);
    layoutLogin->addSpacing(10);
    layoutLogin->addWidget(btnEntrar);
    layoutLogin->addWidget(lblEstadoLogin);
    layoutLogin->addWidget(notaPrueba);
    layoutLogin->addStretch();

    auto* tabRegistro = new QWidget(this);
    auto* layoutReg = new QVBoxLayout(tabRegistro);
    auto* formReg = new QFormLayout();
    formReg->setSpacing(10);

    inputRegNombreCentro = new QLineEdit(this);
    inputRegNombreCentro->setPlaceholderText("Ej: Ambulatorio Urbano III Belén");

    auto* contenedorTipo = new QWidget(tabRegistro);
    auto* chipsTipo = new FlowLayout(contenedorTipo, 0, 8);
    grupoTipoCentro = new QButtonGroup(this);
    grupoTipoCentro->setExclusive(true);
    struct TipoCentro {
        int id;
        QString corto;
        QString completo;
    };
    const std::vector<TipoCentro> tipos{
        {1, "Hospital Tipo IV", "Hospital Tipo IV (Nivel I a V)"},
        {2, "Hospital Tipo II / III", "Hospital Tipo II / III (Nivel II a V)"},
        {3, "Ambulatorio Tipo III / Especial", "Ambulatorio Urbano Tipo III / Especial (Nivel III a V)"},
        {4, "Ambulatorio Tipo I", "Ambulatorio Urbano Tipo I (Nivel IV a V)"}
    };
    for (const auto& tipo : tipos) {
        auto* chip = new QPushButton(tipo.corto, contenedorTipo);
        chip->setProperty("selector", true);
        chip->setProperty("tipoCompleto", tipo.completo);
        chip->setCheckable(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setMinimumWidth(0);
        chip->setToolTip(tipo.completo);
        grupoTipoCentro->addButton(chip, tipo.id);
        chipsTipo->addWidget(chip);
    }
    grupoTipoCentro->button(1)->setChecked(true);

    spinRegCapacidad = new QSpinBox(this);
    spinRegCapacidad->setRange(1, 200);
    spinRegCapacidad->setValue(20);

    inputRegUser = new QLineEdit(this);
    inputRegUser->setPlaceholderText("Nombre de usuario único");
    inputRegPass = new QLineEdit(this);
    inputRegPass->setEchoMode(QLineEdit::Password);
    inputRegPass->setPlaceholderText("Contraseña de acceso");

    formReg->addRow("Nombre del Centro:", inputRegNombreCentro);
    formReg->addRow("Clasificación MPPS:", contenedorTipo);
    formReg->addRow("Capacidad (Camas):", spinRegCapacidad);
    formReg->addRow("Usuario nuevo:", inputRegUser);
    formReg->addRow("Contraseña:", inputRegPass);

    auto* btnRegistrar = new QPushButton("Registrar Centro de Salud", this);
    btnRegistrar->setProperty("primario", true);
    btnRegistrar->setCursor(Qt::PointingHandCursor);

    layoutReg->addLayout(formReg);
    layoutReg->addSpacing(10);
    layoutReg->addWidget(btnRegistrar);
    layoutReg->addStretch();

    pestanasAuth->addTab(tabLogin, QIcon(":/resources/usuario.png"), "Iniciar Sesión");
    pestanasAuth->addTab(tabRegistro, QIcon(":/resources/centro_salud.png"), "Registrar Centro");
    pestanasAuth->setIconSize(QSize(20, 20));
    pestanasAuth->setElideMode(Qt::ElideRight);
    pestanasAuth->setUsesScrollButtons(true);
    pestanasAuth->tabBar()->setExpanding(true);
    pestanasAuth->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto* btnVolver = new QPushButton("⬅ Volver al Menú Principal (Main)", this);
    btnVolver->setCursor(Qt::PointingHandCursor);

    layoutPrincipal->addWidget(titulo);
    layoutPrincipal->addWidget(subtitulo);
    layoutPrincipal->addWidget(pestanasAuth);
    layoutPrincipal->addWidget(btnVolver);

    for (QWidget* campo : {static_cast<QWidget*>(inputLoginUser),
                           static_cast<QWidget*>(inputLoginPass),
                           static_cast<QWidget*>(inputRegNombreCentro),
                           static_cast<QWidget*>(spinRegCapacidad),
                           static_cast<QWidget*>(inputRegUser),
                           static_cast<QWidget*>(inputRegPass)}) {
        campo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }
    for (QWidget* boton : {static_cast<QWidget*>(btnEntrar),
                           static_cast<QWidget*>(btnRegistrar),
                           static_cast<QWidget*>(btnVolver)}) {
        boton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    connect(btnEntrar, &QPushButton::clicked, this, &LoginWidget::procesarLogin);
    connect(btnRegistrar, &QPushButton::clicked, this, &LoginWidget::procesarRegistro);
    connect(btnVolver, &QPushButton::clicked, this, &LoginWidget::volverAlMain);
}

void LoginWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);

    const bool esMovil = width() < 680;
    for (auto* formulario : findChildren<QFormLayout*>()) {
        formulario->setRowWrapPolicy(esMovil ? QFormLayout::WrapAllRows : QFormLayout::DontWrapRows);
        formulario->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        formulario->setLabelAlignment(Qt::AlignLeft);
    }
    if (pestanasAuth != nullptr && pestanasAuth->tabBar() != nullptr) {
        pestanasAuth->tabBar()->setExpanding(esMovil);
        for (int i = 0; i < pestanasAuth->count(); ++i) {
            if (QWidget* pagina = pestanasAuth->widget(i)) {
                if (auto* distribucionPagina = pagina->layout()) {
                    distribucionPagina->invalidate();
                }
                pagina->updateGeometry();
            }
        }
    }
    if (auto* distribucion = layout()) {
        const int margen = esMovil ? 16 : 40;
        distribucion->setContentsMargins(margen, 16, margen, 16);
        distribucion->setSpacing(esMovil ? 10 : 14);
    }
}

void LoginWidget::procesarLogin() {
    QString user = inputLoginUser->text().trimmed();
    QString pass = inputLoginPass->text();

    if (user.isEmpty() || pass.isEmpty()) {
        QMessageBox::warning(this, "Campos vacíos", "Por favor ingrese usuario y contraseña.");
        return;
    }

    api->login(user, pass);
}

void LoginWidget::setLoginLoading(bool cargando) {
    btnEntrar->setEnabled(!cargando);
    btnEntrar->setText(cargando ? "Iniciando sesión…" : "Iniciar Sesión");
    lblEstadoLogin->setText(cargando ? "Conectando con la API…" : "");
}

void LoginWidget::onLoginOk(const SesionCentro& sesion) {
    esperandoLogin = false;
    inputLoginPass->clear();
    emit loginExitoso(sesion);
}

void LoginWidget::onRequestFailed(const QString& operation, const QString& message) {
    if (operation != "login" || !esperandoLogin) {
        return;
    }
    esperandoLogin = false;
    QMessageBox::critical(this, "Error de autenticación", message);
}

void LoginWidget::onRequestFinished() {
    if (esperandoLogin) {
        return;
    }
    setLoginLoading(false);
}

void LoginWidget::procesarRegistro() {
    QString nombre = inputRegNombreCentro->text().trimmed();
    QString user = inputRegUser->text().trimmed();
    QString pass = inputRegPass->text();
    const int nivelMax = grupoTipoCentro->checkedId();
    auto* chipTipo = grupoTipoCentro->button(nivelMax);
    const QString tipoTexto =
        chipTipo != nullptr ? chipTipo->property("tipoCompleto").toString() : QString();
    int capacidad = spinRegCapacidad->value();

    if (nombre.isEmpty() || user.isEmpty() || pass.isEmpty()) {
        QMessageBox::warning(this, "Datos incompletos", "Complete todos los campos para registrar el centro.");
        return;
    }

    CredencialCentro nuevaCredencial{
        user.toStdString(),
        QString(QCryptographicHash::hash(pass.toUtf8(), QCryptographicHash::Sha256).toHex()).toStdString(),
        nombre.toStdString(),
        tipoTexto.toStdString(),
        nivelMax,
        capacidad
    };

    if (repositorioCentros->search(nuevaCredencial) != nullptr) {
        QMessageBox::warning(this, "Usuario existente", "Ese nombre de usuario ya está registrado en el sistema.");
        return;
    }

    repositorioCentros->insert(nuevaCredencial);
    QMessageBox::information(this, "Registro Exitoso",
        "El centro '" + nombre + "' se registró solo en el árbol AVL local de DeSiGNAR.\n"
        "No crea un usuario en la API; use las credenciales del seed para iniciar sesión.");

    inputRegNombreCentro->clear();
    inputRegUser->clear();
    inputRegPass->clear();
    pestanasAuth->setCurrentIndex(0);
}
