#include "FormularioPacienteWidget.hpp"
#include "FlowLayout.hpp"
#include "UiResponsive.hpp"
#ifdef HAVE_QR_FEATURES
#include "QrPacienteWidget.hpp"
#endif
#include <QButtonGroup>
#include <QColor>
#include <QDateTime>
#include <QDesktopServices>
#include <QEventLoop>
#include <QFile>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPointer>
#include <QScrollArea>
#include <QScroller>
#include <QSizePolicy>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

namespace {
const QString kEstiloBotonBlancoFormulario =
    "QPushButton, QPushButton[selector=\"true\"] {"
    "    background-color: #FFFFFF;"
    "    color: #1E293B;"
    "    border: 1.5px solid #CBD5E1;"
    "    border-radius: 10px;"
    "    padding: 9px 18px;"
    "    font-weight: 600;"
    "}"
    "QPushButton:hover, QPushButton[selector=\"true\"]:hover {"
    "    background-color: #F0FDFA;"
    "    border: 1.5px solid #14B8A6;"
    "    color: #0F766E;"
    "}"
    "QPushButton:checked, QPushButton[selector=\"true\"]:checked,"
    " QPushButton[selector=\"true\"]:checked:hover {"
    "    background-color: #CCFBF1;"
    "    border: 2px solid #0D9488;"
    "    color: #0F766E;"
    "    font-weight: 700;"
    "}"
    "QPushButton:disabled, QPushButton[selector=\"true\"]:disabled {"
    "    background-color: #F1F5F9;"
    "    color: #94A3B8;"
    "    border: 1.5px solid #E2E8F0;"
    "}";

QJsonObject leerCatalogo(const QString& ruta) {
    QFile archivo(ruta);
    if (!archivo.open(QIODevice::ReadOnly)) {
        return {};
    }
    QJsonParseError error;
    const QJsonDocument documento = QJsonDocument::fromJson(archivo.readAll(), &error);
    if (error.error != QJsonParseError::NoError) {
        return {};
    }
    return documento.object();
}

QString envolverTexto(const QString& texto, int ancho, const QFontMetrics& metricas) {
    if (ancho <= 0 || texto.isEmpty() || !texto.contains(QLatin1Char(' ')) ||
        metricas.horizontalAdvance(texto) <= ancho) {
        return texto;
    }

    const QStringList palabras = texto.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QString linea;
    QString resultado;
    for (const QString& palabra : palabras) {
        const QString candidata = linea.isEmpty() ? palabra : linea + QLatin1Char(' ') + palabra;
        if (linea.isEmpty() || metricas.horizontalAdvance(candidata) <= ancho) {
            linea = candidata;
            continue;
        }
        if (!resultado.isEmpty()) {
            resultado += QLatin1Char('\n');
        }
        resultado += linea;
        linea = palabra;
    }
    if (!linea.isEmpty()) {
        if (!resultado.isEmpty()) {
            resultado += QLatin1Char('\n');
        }
        resultado += linea;
    }
    return resultado;
}
}  // namespace

FormularioPacienteWidget::FormularioPacienteWidget(QWidget* parent)
    : QWidget(parent) {
    cargarCatalogos();
    bosqueTriaje_.construirDesdeCategorias(catalogoCategorias);
    motorTriaje_ = std::make_unique<MotorTriaje>(bosqueTriaje_, factoresTriaje);
    configurarUI();
    aplicarEstilos();
    configurarGps();
    gestorCentros_.cargarCentros(centrosLocales());
}

void FormularioPacienteWidget::cargarCatalogos() {
    const QJsonObject sintomasDoc = leerCatalogo(":/resources/data/symptoms.json");
    const QJsonObject riesgosDoc = leerCatalogo(":/resources/data/risk_factors.json");
    triageNiveles = leerCatalogo(":/resources/data/triage_levels.json").value("triage_levels").toArray();

    std::map<int, std::vector<OpcionSintoma>> porCategoria;
    for (const QJsonValue& entrada : sintomasDoc.value("symptoms").toArray()) {
        const QJsonObject sintoma = entrada.toObject();
        OpcionSintoma opcion;
        opcion.id = sintoma.value("id").toInt();
        opcion.etiqueta = sintoma.value("label").toString().toStdString();
        opcion.base_points = sintoma.value("base_points").toInt();
        int nivel = sintoma.value("estimated_level").toInt();
        if (nivel < 1 || nivel > 5) {
            nivel = 5;
        }
        opcion.nivel_estimado = static_cast<NivelTriaje>(nivel);
        porCategoria[sintoma.value("category_id").toInt()].push_back(opcion);
    }

    catalogoCategorias.clear();
    for (const QJsonValue& entrada : sintomasDoc.value("categories").toArray()) {
        const QJsonObject categoria = entrada.toObject();
        const int id = categoria.value("id").toInt();
        catalogoCategorias.push_back({id,
                                      categoria.value("name").toString().toStdString(),
                                      porCategoria[id]});
    }

    factoresTriaje.clear();
    for (const QJsonValue& entrada : riesgosDoc.value("age_risk_rules").toArray()) {
        const QJsonObject regla = entrada.toObject();
        factoresTriaje.push_back({regla.value("id").toString().toStdString(),
                                  regla.value("label").toString().toStdString(),
                                  regla.value("points").toInt(),
                                  true,
                                  regla.value("condition").toString().toStdString()});
    }
    for (const QJsonValue& entrada : riesgosDoc.value("risk_factors").toArray()) {
        const QJsonObject factor = entrada.toObject();
        factoresTriaje.push_back({factor.value("id").toString().toStdString(),
                                  factor.value("name").toString().toStdString(),
                                  factor.value("points").toInt(),
                                  false,
                                  ""});
    }
}

void FormularioPacienteWidget::configurarUI() {
    setObjectName("FormularioPacienteWidget");
    setAttribute(Qt::WA_StyledBackground, true);

    auto* lblFondo = new QLabel(this);
    lblFondo->setObjectName("lblFondoPaciente");
    UiResponsive::configurarFondoEscalado(lblFondo, ":/resources/fondo.png");
    lblFondo->setGeometry(rect());
    UiResponsive::actualizarFondoEscalado(lblFondo);
    lblFondo->lower();

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(0, 0, 0, 0);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setObjectName("scrollFormulario");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);

    auto* widgetContenido = new QWidget();
    widgetContenido->setObjectName("contenidoFormulario");
    widgetContenido->setMinimumWidth(0);
    widgetContenido->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    layoutContenido = new QVBoxLayout(widgetContenido);
    layoutContenido->setContentsMargins(24, 20, 24, 20);
    layoutContenido->setSpacing(14);

    auto* lblTitulo = new QLabel("Registro de Emergencia y Triaje", this);
    lblTitulo->setObjectName("tituloFormulario");
    lblTitulo->setAlignment(Qt::AlignCenter);
    lblTitulo->setWordWrap(true);
    layoutContenido->addWidget(lblTitulo);

    const auto crearSeccion = [this](const QString& titulo, const QString& objectName) {
        auto* caja = new QFrame(this);
        caja->setObjectName(objectName);
        caja->setAttribute(Qt::WA_StyledBackground, true);
        caja->setStyleSheet(
            QString("QFrame#%1 { background-color: transparent; border: 1.5px solid #CBECE6; border-radius: 14px; }"
                    "QFrame#%1 QLabel[tituloSeccion=\"true\"] { color: #0D9488; font-size: 14px; font-weight: 700; background: transparent; border: none; }")
                .arg(objectName));
        auto* layout = new QVBoxLayout(caja);
        layout->setContentsMargins(18, 14, 18, 16);
        layout->setSpacing(12);
        auto* lbl = new QLabel(titulo, caja);
        lbl->setWordWrap(true);
        lbl->setProperty("tituloSeccion", true);
        layout->addWidget(lbl);
        return std::pair<QFrame*, QVBoxLayout*>(caja, layout);
    };

    // 1. ¿Quién ha tenido la emergencia?
    auto [cajaAfectado, layoutAfectado] = crearSeccion("¿Quién ha tenido la emergencia?", "cajaAfectado");

    auto* contenedorChipsAfectado = new QWidget(cajaAfectado);
    contenedorChipsAfectado->setStyleSheet("background: transparent;");
    auto* chipsAfectado = new FlowLayout(contenedorChipsAfectado, 0, 10);

    grupoAfectado = new QButtonGroup(this);
    grupoAfectado->setExclusive(true);
    const QStringList opcionesAfectado{"Yo", "Un familiar", "Un desconocido"};
    for (int i = 0; i < opcionesAfectado.size(); ++i) {
        auto* btn = crearChip(opcionesAfectado.at(i), contenedorChipsAfectado, grupoAfectado, i + 1);
        chipsAfectado->addWidget(btn);
    }
    layoutAfectado->addWidget(contenedorChipsAfectado);
    layoutContenido->addWidget(cajaAfectado);

    // 2. Datos Personales (Grid Responsivo: Fila 1 Sexo + Edad compacta; Fila 2 Nombre + Apellido en 2 columnas)
    auto [cajaPersonales, layoutPersonales] = crearSeccion("Datos Personales", "cajaPersonales");
    auto* gridPersonalesWidget = new QWidget(cajaPersonales);
    gridPersonalesWidget->setObjectName("gridPersonalesWidget");
    gridPersonalesWidget->setStyleSheet("background: transparent;");
    auto* gridPersonales = new QGridLayout(gridPersonalesWidget);
    gridPersonales->setObjectName("gridPersonales");
    gridPersonales->setContentsMargins(0, 0, 0, 0);
    gridPersonales->setHorizontalSpacing(16);
    gridPersonales->setVerticalSpacing(12);

    // Bloque Sexo
    auto* bloqueSexo = new QWidget(gridPersonalesWidget);
    bloqueSexo->setObjectName("bloqueSexo");
    bloqueSexo->setStyleSheet("background: transparent;");
    auto* laySexo = new QVBoxLayout(bloqueSexo);
    laySexo->setContentsMargins(0, 0, 0, 0);
    laySexo->setSpacing(6);
    auto* lblSexo = new QLabel("Sexo:", bloqueSexo);
    lblSexo->setStyleSheet("font-weight: 700; color: #1E293B; background: transparent;");
    auto* contenedorSexo = new QWidget(bloqueSexo);
    contenedorSexo->setStyleSheet("background: transparent;");
    auto* chipsSexo = new FlowLayout(contenedorSexo, 0, 8);
    grupoSexo = new QButtonGroup(this);
    grupoSexo->setExclusive(true);
    chipsSexo->addWidget(crearChip("Femenino", contenedorSexo, grupoSexo, 1));
    chipsSexo->addWidget(crearChip("Masculino", contenedorSexo, grupoSexo, 2));
    laySexo->addWidget(lblSexo);
    laySexo->addWidget(contenedorSexo);

    // Bloque Edad (compacto)
    // Bloque Edad (proporcional a la columna para mantener armonía con Nombre/Apellido)
    auto* bloqueEdad = new QWidget(gridPersonalesWidget);
    bloqueEdad->setObjectName("bloqueEdad");
    bloqueEdad->setStyleSheet("background: transparent;");
    auto* layEdad = new QVBoxLayout(bloqueEdad);
    layEdad->setContentsMargins(0, 0, 0, 0);
    layEdad->setSpacing(6);
    auto* lblEdad = new QLabel("Edad (opcional):", bloqueEdad);
    lblEdad->setStyleSheet("font-weight: 700; color: #1E293B; background: transparent;");
    spinEdad = new QSpinBox(bloqueEdad);
    spinEdad->setRange(0, 120);
    spinEdad->setSpecialValueText("No informada");
    spinEdad->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    spinEdad->setAutoFillBackground(true);
    spinEdad->setStyleSheet(
        "QSpinBox { background-color: #FFFFFF; color: #0F172A; border: 1.5px solid #CBD5E1; border-radius: 10px; padding: 8px 12px; }"
        "QSpinBox:focus { border: 1.5px solid #0D9488; }");
    layEdad->addWidget(lblEdad);
    layEdad->addWidget(spinEdad);

    // Bloque Nombre
    auto* bloqueNombre = new QWidget(gridPersonalesWidget);
    bloqueNombre->setObjectName("bloqueNombre");
    bloqueNombre->setStyleSheet("background: transparent;");
    auto* layNombre = new QVBoxLayout(bloqueNombre);
    layNombre->setContentsMargins(0, 0, 0, 0);
    layNombre->setSpacing(6);
    auto* lblNombre = new QLabel("Nombre (opcional):", bloqueNombre);
    lblNombre->setStyleSheet("font-weight: 700; color: #1E293B; background: transparent;");
    txtNombre = new QLineEdit(bloqueNombre);
    txtNombre->setPlaceholderText("Ingrese el nombre (opcional)");
    txtNombre->setAutoFillBackground(true);
    txtNombre->setStyleSheet(
        "QLineEdit { background-color: #FFFFFF; color: #0F172A; border: 1.5px solid #CBD5E1; border-radius: 10px; padding: 8px 12px; }"
        "QLineEdit:focus { border: 1.5px solid #0D9488; }");
    layNombre->addWidget(lblNombre);
    layNombre->addWidget(txtNombre);

    // Bloque Apellido
    auto* bloqueApellido = new QWidget(gridPersonalesWidget);
    bloqueApellido->setObjectName("bloqueApellido");
    bloqueApellido->setStyleSheet("background: transparent;");
    auto* layApellido = new QVBoxLayout(bloqueApellido);
    layApellido->setContentsMargins(0, 0, 0, 0);
    layApellido->setSpacing(6);
    auto* lblApellido = new QLabel("Apellido (opcional):", bloqueApellido);
    lblApellido->setStyleSheet("font-weight: 700; color: #1E293B; background: transparent;");
    txtApellido = new QLineEdit(bloqueApellido);
    txtApellido->setPlaceholderText("Ingrese el apellido (opcional)");
    txtApellido->setAutoFillBackground(true);
    txtApellido->setStyleSheet(
        "QLineEdit { background-color: #FFFFFF; color: #0F172A; border: 1.5px solid #CBD5E1; border-radius: 10px; padding: 8px 12px; }"
        "QLineEdit:focus { border: 1.5px solid #0D9488; }");
    layApellido->addWidget(lblApellido);
    layApellido->addWidget(txtApellido);

    // Posición inicial escritorio (2 columnas simétricas 50% / 50%)
    gridPersonales->addWidget(bloqueSexo, 0, 0);
    gridPersonales->addWidget(bloqueEdad, 0, 1);
    gridPersonales->addWidget(bloqueNombre, 1, 0);
    gridPersonales->addWidget(bloqueApellido, 1, 1);
    gridPersonales->setColumnStretch(0, 1);
    gridPersonales->setColumnStretch(1, 1);

    layoutPersonales->addWidget(gridPersonalesWidget);
    layoutContenido->addWidget(cajaPersonales);

    // 3. Ubicación de la emergencia (3 columnas en una fila: Buscador + Buscar + Detectar ubicación)
    auto [cajaUbicacion, layoutUbicacion] = crearSeccion("Ubicación de la emergencia", "cajaUbicacion");

    txtUbicacion = new QLineEdit(cajaUbicacion);
    txtUbicacion->setVisible(false);

    mapaSelector = new MapaSelectorWidget(cajaUbicacion);
    mapaSelector->setMinimumHeight(300);

    auto* barraUbicacion3Col = new QWidget(cajaUbicacion);
    barraUbicacion3Col->setObjectName("barraUbicacion3Col");
    barraUbicacion3Col->setStyleSheet("background: transparent;");
    auto* filaUbicacion = new QBoxLayout(QBoxLayout::LeftToRight, barraUbicacion3Col);
    filaUbicacion->setObjectName("filaUbicacion3Col");
    filaUbicacion->setContentsMargins(0, 0, 0, 0);
    filaUbicacion->setSpacing(10);

    btnUbicacion = new QPushButton("Detectar ubicación", barraUbicacion3Col);
    btnUbicacion->setIcon(QIcon(":/resources/location.png"));
    btnUbicacion->setIconSize(QSize(18, 18));
    btnUbicacion->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // Extraer el buscador y botón Buscar de MapaSelectorWidget para alinearlos en las 3 columnas exactas
    QLineEdit* buscadorMapa = mapaSelector->findChild<QLineEdit*>();
    QPushButton* btnBuscarMapa = nullptr;
    for (auto* btn : mapaSelector->findChildren<QPushButton*>()) {
        if (btn->text().contains("Buscar", Qt::CaseInsensitive)) {
            btnBuscarMapa = btn;
            break;
        }
    }

    if (buscadorMapa != nullptr && btnBuscarMapa != nullptr) {
        buscadorMapa->setParent(barraUbicacion3Col);
        buscadorMapa->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btnBuscarMapa->setParent(barraUbicacion3Col);
        btnBuscarMapa->setIcon(QIcon(":/resources/search.png"));
        btnBuscarMapa->setIconSize(QSize(18, 18));
        btnBuscarMapa->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        filaUbicacion->addWidget(buscadorMapa, 1);   // Columna 1: Buscador (expansible)
        filaUbicacion->addWidget(btnBuscarMapa, 0);  // Columna 2: Botón Buscar + icono
        filaUbicacion->addWidget(btnUbicacion, 0);   // Columna 3: Botón Detectar ubicación + icono
    } else {
        filaUbicacion->addWidget(btnUbicacion, 1);
    }

    layoutUbicacion->addWidget(barraUbicacion3Col);
    layoutUbicacion->addWidget(mapaSelector, 1);

    lblCoordenadas = new QLabel(QString(), cajaUbicacion);
    lblCoordenadas->setVisible(false);
    lblUbicacionEstado = new QLabel(QString(), cajaUbicacion);
    lblUbicacionEstado->setVisible(false);
    layoutContenido->addWidget(cajaUbicacion);

    // 4. Paso 1 - Factores de Riesgo
    auto [cajaRiesgos, layoutRiesgos] = crearSeccion("Paso 1 - Factores de Riesgo", "cajaRiesgos");
    auto* contenedorRiesgos = new QWidget(cajaRiesgos);
    contenedorRiesgos->setStyleSheet("background: transparent;");
    auto* chipsRiesgos = new FlowLayout(contenedorRiesgos, 0, 8);
    const QJsonObject riesgosDoc = leerCatalogo(":/resources/data/risk_factors.json");
    for (const QJsonValue& entrada : riesgosDoc.value("risk_factors").toArray()) {
        const QJsonObject factor = entrada.toObject();
        const QString id = factor.value("id").toString();
        const QString etiqueta = factor.value("name").toString();
        auto* chip = crearChip(etiqueta, contenedorRiesgos);
        chip->setToolTip(factor.value("description").toString());
        const QJsonObject restricciones = factor.value("constraints").toObject();
        chip->setProperty("sexoRequerido", restricciones.value("sex").toString());
        chip->setProperty("edadMin", restricciones.value("min_age").toInt());
        chip->setProperty("edadMax", restricciones.value("max_age").toInt());
        checkFactores[id] = chip;
        chipsRiesgos->addWidget(chip);
    }
    layoutRiesgos->addWidget(contenedorRiesgos);
    layoutContenido->addWidget(cajaRiesgos);

    // 5. Paso 2 - Área y Síntomas (Jerárquico)
    auto [cajaClinico, layoutClinico] = crearSeccion("Paso 2 - Área y Síntomas", "cajaClinico");

    widgetCategorias = new QWidget(cajaClinico);
    widgetCategorias->setObjectName("contenedorCategorias");
    widgetCategorias->setStyleSheet("background: transparent;");
    layoutCategorias = new FlowLayout(widgetCategorias, 0, 8);
    grupoCategoria = new QButtonGroup(this);
    grupoCategoria->setExclusive(true);
    for (int id : bosqueTriaje_.categorias()) {
        layoutCategorias->addWidget(crearChip(
            QString::fromStdString(bosqueTriaje_.nombreCategoria(id)), widgetCategorias, grupoCategoria, id));
    }
    layoutClinico->addWidget(widgetCategorias);

    widgetPanelSintomas = new QWidget(cajaClinico);
    widgetPanelSintomas->setMinimumWidth(0);
    widgetPanelSintomas->setStyleSheet("background: transparent;");
    auto* layoutPanelSintomas = new QVBoxLayout(widgetPanelSintomas);
    layoutPanelSintomas->setContentsMargins(0, 0, 0, 0);
    layoutPanelSintomas->setSpacing(10);

    auto* barraCategoria = new QWidget(widgetPanelSintomas);
    barraCategoria->setObjectName("barraCategoriaSeleccionada");
    auto* layoutBarraCategoria = new QHBoxLayout(barraCategoria);
    layoutBarraCategoria->setContentsMargins(12, 10, 12, 10);
    layoutBarraCategoria->setSpacing(8);
    lblCategoriaSeleccionada = new QLabel(barraCategoria);
    lblCategoriaSeleccionada->setObjectName("lblCategoriaSeleccionada");
    lblCategoriaSeleccionada->setWordWrap(true);
    btnCambiarCategoria = new QPushButton("← Cambiar categoría", barraCategoria);
    btnCambiarCategoria->setObjectName("btnCambiarCategoria");
    btnCambiarCategoria->setCursor(Qt::PointingHandCursor);
    btnCambiarCategoria->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    layoutBarraCategoria->addWidget(lblCategoriaSeleccionada, 1);
    layoutBarraCategoria->addWidget(btnCambiarCategoria);
    layoutPanelSintomas->addWidget(barraCategoria);

    widgetSintomas = new QWidget(widgetPanelSintomas);
    widgetSintomas->setObjectName("contenedorSintomas");
    widgetSintomas->setMinimumWidth(0);
    layoutSintomas = new FlowLayout(widgetSintomas, 0, 8);
    layoutPanelSintomas->addWidget(widgetSintomas);

    widgetPanelSintomas->hide();
    layoutClinico->addWidget(widgetPanelSintomas);

    lblGuiaSintomas = new QLabel(QString(), this);
    lblGuiaSintomas->setVisible(false);
    layoutContenido->addWidget(cajaClinico);

    lblEstadoFormulario = new QLabel(QString(), this);
    lblEstadoFormulario->setVisible(false);
    layoutContenido->addWidget(lblEstadoFormulario);

    layoutBotones = new QHBoxLayout();
    layoutBotones->setSpacing(10);
    btnVolver = new QPushButton("Volver a Inicio", this);
    btnEvaluar = new QPushButton("Evaluar →", this);
    btnEvaluar->setObjectName("btnEvaluar");
    btnEvaluar->setProperty("primario", true);
    layoutBotones->addWidget(btnVolver);
    layoutBotones->addWidget(btnEvaluar);
    layoutContenido->addLayout(layoutBotones);
    layoutContenido->addStretch();

    scrollArea->setWidget(widgetContenido);
    UiResponsive::configurarScroll(scrollArea, UiResponsive::esModoMovil(this));
    layoutPrincipal->addWidget(scrollArea);

    connect(grupoSexo, &QButtonGroup::idClicked, this,
            [this](int) { verificarEmbarazo(); });
    connect(spinEdad, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &FormularioPacienteWidget::verificarEmbarazo);
    connect(grupoCategoria, &QButtonGroup::idClicked,
            this, &FormularioPacienteWidget::onCategoriaCambiada);
    connect(btnCambiarCategoria, &QPushButton::clicked, this, [this]() {
        if (auto* boton = grupoCategoria->checkedButton()) {
            grupoCategoria->setExclusive(false);
            boton->setChecked(false);
            grupoCategoria->setExclusive(true);
        }
        onCategoriaCambiada(-1);
    });
    connect(mapaSelector, &MapaSelectorWidget::ubicacionSeleccionada,
            this, &FormularioPacienteWidget::onUbicacionSeleccionada);
    connect(btnUbicacion, &QPushButton::clicked, this, &FormularioPacienteWidget::detectarUbicacion);
    connect(btnVolver, &QPushButton::clicked, this, &FormularioPacienteWidget::volverAlMain);
    connect(btnEvaluar, &QPushButton::clicked, this, &FormularioPacienteWidget::enviarFormulario);

    for (QWidget* campo : {static_cast<QWidget*>(txtNombre),
                           static_cast<QWidget*>(txtApellido)}) {
        campo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }
    for (QWidget* boton : {static_cast<QWidget*>(btnVolver),
                           static_cast<QWidget*>(btnEvaluar),
                           static_cast<QWidget*>(btnCambiarCategoria)}) {
        if (boton != nullptr) {
            boton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }
    }
    mapaSelector->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void FormularioPacienteWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);

    if (auto* lblFondo = findChild<QLabel*>("lblFondoPaciente")) {
        lblFondo->setGeometry(rect());
        UiResponsive::actualizarFondoEscalado(lblFondo);
        lblFondo->lower();
    }

    const bool esMovil = UiResponsive::esModoMovil(this);
    const bool cambioModo = !disenoMovilInicializado || esMovil != disenoMovilActual;
    if (cambioModo) {
        for (auto* scroll : findChildren<QScrollArea*>()) {
            UiResponsive::configurarScroll(scroll, esMovil);
        }

        // Reorganizar grid de Datos Personales entre 2 columnas (PC) y 1 columna (móvil)
        if (auto* gridPersonales = findChild<QGridLayout*>("gridPersonales")) {
            auto* bloqueSexo = findChild<QWidget*>("bloqueSexo");
            auto* bloqueEdad = findChild<QWidget*>("bloqueEdad");
            auto* bloqueNombre = findChild<QWidget*>("bloqueNombre");
            auto* bloqueApellido = findChild<QWidget*>("bloqueApellido");
            if (bloqueSexo && bloqueEdad && bloqueNombre && bloqueApellido) {
                gridPersonales->removeWidget(bloqueSexo);
                gridPersonales->removeWidget(bloqueEdad);
                gridPersonales->removeWidget(bloqueNombre);
                gridPersonales->removeWidget(bloqueApellido);

                if (esMovil) {
                    gridPersonales->addWidget(bloqueSexo, 0, 0);
                    gridPersonales->addWidget(bloqueEdad, 1, 0);
                    gridPersonales->addWidget(bloqueNombre, 2, 0);
                    gridPersonales->addWidget(bloqueApellido, 3, 0);
                    gridPersonales->setColumnStretch(0, 1);
                    gridPersonales->setColumnStretch(1, 0);
                } else {
                    gridPersonales->addWidget(bloqueSexo, 0, 0);
                    gridPersonales->addWidget(bloqueEdad, 0, 1);
                    gridPersonales->addWidget(bloqueNombre, 1, 0);
                    gridPersonales->addWidget(bloqueApellido, 1, 1);
                    gridPersonales->setColumnStretch(0, 1);
                    gridPersonales->setColumnStretch(1, 1);
                }
            }
        }

        // Responsividad en barra de ubicación (3 columnas en PC, apilado justificado en móvil)
        if (auto* filaUbic = findChild<QBoxLayout*>("filaUbicacion3Col")) {
            filaUbic->setDirection(esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
            for (int i = 0; i < filaUbic->count(); ++i) {
                if (QWidget* w = filaUbic->itemAt(i)->widget()) {
                    if (!qobject_cast<QLineEdit*>(w)) {
                        w->setSizePolicy(esMovil ? QSizePolicy::Expanding : QSizePolicy::Preferred,
                                         QSizePolicy::Fixed);
                    }
                }
            }
        }

        // Justificar y centrar chips en pantallas pequeñas para evitar huecos disparejos
        for (auto* chip : findChildren<QPushButton*>()) {
            if (chip->property("selector").toBool()) {
                chip->setSizePolicy(esMovil ? QSizePolicy::Expanding : QSizePolicy::Preferred,
                                    QSizePolicy::Fixed);
            }
        }

        if (layoutContenido != nullptr) {
            layoutContenido->setContentsMargins(esMovil ? 14 : 24, 16, esMovil ? 14 : 24, 16);
            layoutContenido->setSpacing(esMovil ? 12 : 14);
        }
        const QBoxLayout::Direction direccion =
            esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
        if (layoutBotones != nullptr) {
            layoutBotones->setDirection(direccion);
        }
        if (btnCambiarCategoria != nullptr) {
            btnCambiarCategoria->setSizePolicy(esMovil ? QSizePolicy::Expanding : QSizePolicy::Maximum,
                                                QSizePolicy::Fixed);
        }
        if (auto* barra = findChild<QWidget*>("barraCategoriaSeleccionada")) {
            if (auto* lay = qobject_cast<QBoxLayout*>(barra->layout())) {
                lay->setDirection(direccion);
            }
        }
        disenoMovilInicializado = true;
        disenoMovilActual = esMovil;
    }

    ajustarEtiquetasChips();
}

void FormularioPacienteWidget::ajustarEtiquetasChips() {
    const bool esMovil = UiResponsive::esModoMovil(this);
    int anchoBase = width();
    if (auto* scroll = findChild<QScrollArea*>("scrollFormulario")) {
        if (scroll->viewport() != nullptr && scroll->viewport()->width() > 0) {
            anchoBase = scroll->viewport()->width();
        }
    }
    const int anchoTexto = qMax(140, anchoBase - (esMovil ? 116 : 84));
    if (anchoTexto == anchoChipsAplicado) {
        return;
    }
    anchoChipsAplicado = anchoTexto;
    for (auto* boton : findChildren<QPushButton*>()) {
        const QVariant original = boton->property("textoOriginal");
        if (!original.isValid()) {
            continue;
        }
        const QString ajustado = envolverTexto(original.toString(), anchoTexto, boton->fontMetrics());
        if (boton->text() != ajustado) {
            boton->setText(ajustado);
        }
    }
}

QPushButton* FormularioPacienteWidget::crearChip(const QString& texto, QWidget* parent,
                                                  QButtonGroup* grupo, int id) {
    auto* boton = new QPushButton(texto, parent);
    boton->setProperty("selector", true);
    boton->setProperty("textoOriginal", texto);
    boton->setCheckable(true);
    boton->setCursor(Qt::PointingHandCursor);
    boton->setMinimumWidth(0);
    boton->setSizePolicy(UiResponsive::esModoMovil(this) ? QSizePolicy::Expanding
                                                         : QSizePolicy::Preferred,
                         QSizePolicy::Fixed);
    boton->setAutoFillBackground(true);
    boton->setStyleSheet(kEstiloBotonBlancoFormulario);
    if (grupo != nullptr) {
        grupo->addButton(boton, id);
    }
    return boton;
}

void FormularioPacienteWidget::configurarGps() {
#ifdef HAVE_QT_POSITIONING
    fuenteGps = QGeoPositionInfoSource::createDefaultSource(this);
    if (fuenteGps == nullptr) {
        return;
    }

    temporizadorGps = new QTimer(this);
    temporizadorGps->setSingleShot(true);
    connect(temporizadorGps, &QTimer::timeout, this, &FormularioPacienteWidget::fallbackUbicacionPorIp);

    connect(fuenteGps, &QGeoPositionInfoSource::positionUpdated,
            this, &FormularioPacienteWidget::onPosicionActualizada);
    connect(fuenteGps, &QGeoPositionInfoSource::errorOccurred, this,
            [this](QGeoPositionInfoSource::Error) {
                if (!esperandoGps) {
                    return;
                }
                esperandoGps = false;
                temporizadorGps->stop();
                fuenteGps->stopUpdates();
                fallbackUbicacionPorIp();
            });
    fuenteGps->setUpdateInterval(2000);
#endif
}

void FormularioPacienteWidget::setApiClient(ApiClient* client) {
    api = client;
}

void FormularioPacienteWidget::setCentros(const QVector<CentroInfo>& centros) {
    std::vector<CentroSalud> cargados;
    if (centros.isEmpty()) {
        cargados = centrosLocales();
    } else {
        cargados.reserve(static_cast<std::size_t>(centros.size()));
        for (const CentroInfo& info : centros) {
            CentroSalud centro;
            centro.id = info.centerId;
            centro.nombre = info.name.toStdString();
            centro.nivel_complejidad = info.nivelComplejidad;
            centro.capacidad_total = info.capacidadTotal;
            centro.capacidad_disponible = info.capacidadDisponible;
            centro.cola_actual = info.colaActual;
            centro.latitud = info.latitude;
            centro.longitud = info.longitude;
            cargados.push_back(centro);
        }
    }
    gestorCentros_.cargarCentros(cargados);
}

std::vector<CentroSalud> FormularioPacienteWidget::centrosLocales() const {
    const QJsonObject catalogo = leerCatalogo(":/resources/data/centros.json");
    std::vector<CentroSalud> resultado;
    for (const QJsonValue& entrada : catalogo.value("centers").toArray()) {
        const CentroInfo info = CentroInfo::fromJson(entrada.toObject());
        if (info.centerId <= 0 || qFuzzyIsNull(info.latitude) || qFuzzyIsNull(info.longitude)) {
            continue;
        }
        CentroSalud centro;
        centro.id = info.centerId;
        centro.nombre = info.name.toStdString();
        centro.nivel_complejidad = info.nivelComplejidad;
        centro.capacidad_total = info.capacidadTotal;
        centro.capacidad_disponible = info.capacidadDisponible;
        centro.cola_actual = info.colaActual;
        centro.latitud = info.latitude;
        centro.longitud = info.longitude;
        resultado.push_back(centro);
    }
    return resultado;
}

void FormularioPacienteWidget::setEnviando(bool cargando) {
    enviando = cargando;
    btnEvaluar->setEnabled(!cargando);
    btnEvaluar->setText(cargando ? "Evaluando…" : "Evaluar →");
}

void FormularioPacienteWidget::verificarEmbarazo() {
    const char sexo = sexoSeleccionado();
    const int edad = spinEdad->value();

    for (auto it = checkFactores.cbegin(); it != checkFactores.cend(); ++it) {
        QPushButton* chk = it->second;
        bool okMin = false;
        bool okMax = false;
        const int min = chk->property("edadMin").toInt(&okMin);
        const int max = chk->property("edadMax").toInt(&okMax);
        const QString sexoRequerido = chk->property("sexoRequerido").toString();

        bool habilitado = true;
        if (!sexoRequerido.isEmpty() && sexo != sexoRequerido.at(0)) {
            habilitado = false;
        }
        if (habilitado && okMin && min > 0 && edad < min) {
            habilitado = false;
        }
        if (habilitado && okMax && max > 0 && edad > max) {
            habilitado = false;
        }

        chk->setEnabled(habilitado);
        if (!habilitado) {
            chk->setChecked(false);
        }
    }
}

void FormularioPacienteWidget::reconstruirSintomas() {
    QLayoutItem* item = nullptr;
    while ((item = layoutSintomas->takeAt(0)) != nullptr) {
        if (item->widget() != nullptr) {
            delete item->widget();
        }
        delete item;
    }
    checkSintomas.clear();
    anchoChipsAplicado = -1;
}

void FormularioPacienteWidget::onCategoriaCambiada(int id) {
    categoriaActual = id > 0 ? id : -1;
    reconstruirSintomas();
    opcionesCategoriaActual.clear();

    if (categoriaActual < 0) {
        if (lblCategoriaSeleccionada != nullptr) {
            lblCategoriaSeleccionada->clear();
        }
        if (widgetPanelSintomas != nullptr) {
            widgetPanelSintomas->hide();
        }
        if (widgetCategorias != nullptr) {
            widgetCategorias->show();
        }
        return;
    }

    opcionesCategoriaActual = bosqueTriaje_.opcionesCategoria(categoriaActual);
    if (lblCategoriaSeleccionada != nullptr) {
        lblCategoriaSeleccionada->setText(
            QString::fromStdString(bosqueTriaje_.nombreCategoria(categoriaActual)));
    }
    if (widgetCategorias != nullptr) {
        widgetCategorias->hide();
    }
    if (widgetPanelSintomas != nullptr) {
        widgetPanelSintomas->show();
    }

    for (const OpcionSintoma& opcion : opcionesCategoriaActual) {
        auto* chip = crearChip(QString::fromStdString(opcion.etiqueta), widgetSintomas);
        layoutSintomas->addWidget(chip);
        checkSintomas[opcion.id] = chip;
    }

    ajustarEtiquetasChips();
    if (layoutSintomas != nullptr) {
        layoutSintomas->activate();
    }
    if (widgetSintomas != nullptr) {
        widgetSintomas->updateGeometry();
    }
}

void FormularioPacienteWidget::detectarUbicacion() {
    if (esperandoGps) {
        return;
    }

#ifdef HAVE_QT_POSITIONING
    if (fuenteGps == nullptr || temporizadorGps == nullptr) {
        fallbackUbicacionPorIp();
        return;
    }

    esperandoGps = true;
    temporizadorGps->start(2000);
    fuenteGps->requestUpdate(2000);
#else
    fallbackUbicacionPorIp();
#endif
}

#ifdef HAVE_QT_POSITIONING
void FormularioPacienteWidget::onPosicionActualizada(const QGeoPositionInfo& info) {
    if (!esperandoGps) {
        return;
    }

    const QGeoCoordinate coord = info.coordinate();
    if (!coord.isValid()) {
        return;
    }

    esperandoGps = false;
    temporizadorGps->stop();
    fuenteGps->stopUpdates();

    if (qFuzzyIsNull(coord.latitude()) && qFuzzyIsNull(coord.longitude())) {
        fallbackUbicacionPorIp();
        return;
    }

    mapaSelector->setUbicacion(coord.latitude(), coord.longitude());
}
#endif

void FormularioPacienteWidget::fallbackUbicacionPorIp() {
    esperandoGps = false;

    QNetworkRequest solicitud(
        QUrl(QStringLiteral("http://ip-api.com/json/?fields=status,lat,lon,city")));
    solicitud.setRawHeader("Accept", "application/json");
    solicitud.setRawHeader("User-Agent", "TriageProject/1.0");

    auto centrarEnMerida = [this](const QString&) {
        mapaSelector->setUbicacion(8.5897, -71.1561);
    };

    QNetworkReply* respuesta = redUbicacion.get(solicitud);
    QTimer::singleShot(6000, respuesta, [respuesta]() { respuesta->abort(); });
    connect(respuesta, &QNetworkReply::finished, this, [this, respuesta, centrarEnMerida]() {
        respuesta->deleteLater();
        if (respuesta->error() != QNetworkReply::NoError) {
            centrarEnMerida("No se pudo detectar la ubicación por IP.");
            return;
        }

        const QJsonObject datos = QJsonDocument::fromJson(respuesta->readAll()).object();
        if (datos.value("status").toString() != QStringLiteral("success")) {
            centrarEnMerida("Ubicación por IP no disponible.");
            return;
        }

        const double lat = datos.value("lat").toDouble(latPaciente);
        const double lng = datos.value("lon").toDouble(lngPaciente);
        if (lat < -90.0 || lat > 90.0 || lng < -180.0 || lng > 180.0 ||
            qFuzzyIsNull(lat) || qFuzzyIsNull(lng)) {
            centrarEnMerida("Ubicación por IP inválida.");
            return;
        }

        if (MotorEnrutamiento::distanciaKm(8.5897, -71.1561, lat, lng) > 80.0) {
            centrarEnMerida("La IP está fuera del área de Mérida.");
            return;
        }

        mapaSelector->setUbicacion(lat, lng);
    });
}

void FormularioPacienteWidget::onUbicacionSeleccionada(double latitud, double longitud) {
    if (qFuzzyIsNull(latitud)) {
        latitud = 8.5897;
        longitud = -71.1561;
    }
    latPaciente = latitud;
    lngPaciente = longitud;

    if (esperandoGps) {
        esperandoGps = false;
#ifdef HAVE_QT_POSITIONING
        if (temporizadorGps != nullptr) {
            temporizadorGps->stop();
        }
        if (fuenteGps != nullptr) {
            fuenteGps->stopUpdates();
        }
#endif
    }
}

char FormularioPacienteWidget::sexoSeleccionado() const {
    const int id = grupoSexo != nullptr ? grupoSexo->checkedId() : -1;
    return id == 1 ? 'F' : (id == 2 ? 'M' : '\0');
}

bool FormularioPacienteWidget::calcularTriajeYCentro(ResultadoTriaje& triaje,
                                                     ResultadoEnrutamiento& ruta) const {
    if (categoriaActual < 0 || checkSintomas.empty()) {
        return false;
    }

    std::map<int, std::vector<int>> seleccion;
    for (const auto& [id, chk] : checkSintomas) {
        if (chk->isChecked()) {
            seleccion[categoriaActual].push_back(id);
        }
    }
    if (seleccion.empty()) {
        return false;
    }

    std::vector<std::string> factoresActivos;
    for (const auto& [id, chk] : checkFactores) {
        if (chk->isChecked()) {
            factoresActivos.push_back(id.toStdString());
        }
    }

    const char sexo = sexoSeleccionado() == 'F' ? 'F' : 'M';
    triaje = motorTriaje_->evaluar(seleccion, spinEdad->value(), sexo, factoresActivos);
    if (triaje.sin_sintomas) {
        return false;
    }

    ruta = motorEnrutamiento_.recomendar(triaje, latPaciente, lngPaciente, gestorCentros_);
    return true;
}

bool FormularioPacienteWidget::allowAmbulancia(NivelTriaje nivel) const {
    const bool porDefecto = nivel <= NivelTriaje::II;
    for (const QJsonValue& entrada : triageNiveles) {
        const QJsonObject objeto = entrada.toObject();
        if (objeto.value("level").toInt() == static_cast<int>(nivel)) {
            const QJsonValue valor = objeto.value("allow_ambulance");
            return valor.isBool() ? valor.toBool() : porDefecto;
        }
    }
    return porDefecto;
}

void FormularioPacienteWidget::enviarFormulario() {
    if (enviando) {
        return;
    }

    const QString nombre = txtNombre->text().trimmed();
    const QString apellido = txtApellido->text().trimmed();
    const int edad = spinEdad->value();
    if (grupoAfectado->checkedId() <= 0 || grupoSexo->checkedId() <= 0) {
        QMessageBox::warning(this, "Datos incompletos",
                             "Seleccione quién tuvo la emergencia y el sexo del paciente.");
        return;
    }

    ResultadoTriaje resTriaje;
    ResultadoEnrutamiento resRuta;
    if (!calcularTriajeYCentro(resTriaje, resRuta)) {
        QMessageBox::warning(this, "Datos incompletos",
                             "Seleccione un área principal y al menos un síntoma de esa rama.");
        return;
    }

    if (resRuta.sin_centro_disponible) {
        QMessageBox::warning(this, "Sin centro disponible",
            QString("No hay un centro de salud apto para el nivel de triaje %1. "
                    "Coordenadas usadas: lat=%2, lng=%3. "
                    "Ajuste la ubicación en el mapa o revise los datos de los centros.")
                .arg(QString::fromStdString(to_string(resTriaje.nivel_final)))
                .arg(latPaciente, 0, 'f', 6)
                .arg(lngPaciente, 0, 'f', 6));
        return;
    }

    std::vector<int> idsSintomas;
    QStringList etiquetasSintomas;
    for (const auto& entrada : checkSintomas) {
        const int id = entrada.first;
        QPushButton* chk = entrada.second;
        if (!chk->isChecked()) {
            continue;
        }
        idsSintomas.push_back(id);
        auto it = std::find_if(opcionesCategoriaActual.begin(), opcionesCategoriaActual.end(),
                               [id](const OpcionSintoma& opcion) { return opcion.id == id; });
        if (it != opcionesCategoriaActual.end()) {
            etiquetasSintomas.append(QString::fromStdString(it->etiqueta));
        }
    }

    std::vector<std::string> idsFactoresActivos;
    for (const auto& [id, chk] : checkFactores) {
        if (chk->isChecked()) {
            idsFactoresActivos.push_back(id.toStdString());
        }
    }

    const int nivel = static_cast<int>(resTriaje.nivel_final);
    const int puntaje = resTriaje.puntuacion_categoria_ganadora +
                        resTriaje.puntuacion_factores_riesgo;
    const double distancia = MotorEnrutamiento::distanciaKm(
        latPaciente, lngPaciente,
        resRuta.centro_recomendado.latitud, resRuta.centro_recomendado.longitud);
    const char sexo = sexoSeleccionado();

    QJsonArray sintomasJson;
    for (int id : idsSintomas) {
        sintomasJson.append(id);
    }
    QJsonArray factoresJson;
    for (const std::string& id : idsFactoresActivos) {
        factoresJson.append(QString::fromStdString(id));
    }

    QJsonObject datos;
    datos["center_id"] = resRuta.centro_recomendado.id;
    datos["center_name"] = QString::fromStdString(resRuta.centro_recomendado.nombre);
    datos["route_score"] = resRuta.score;
    datos["distancia_estimada_km"] = distancia;
    datos["first_name"] = nombre;
    datos["last_name"] = apellido;
    datos["age"] = edad;
    datos["sex"] = sexo == 'F' ? "F" : "M";
    datos["triage_level"] = nivel;
    datos["triage_score"] = puntaje;
    datos["winning_category"] = QString::fromStdString(resTriaje.categoria_ganadora);
    datos["symptoms"] = etiquetasSintomas.join(" | ");
    datos["symptom_ids"] = sintomasJson;
    datos["risk_factor_ids"] = factoresJson;
    datos["ambulance_requested"] = allowAmbulancia(resTriaje.nivel_final);
    const QString referencia = txtUbicacion->text().trimmed();
    datos["location"] = referencia.isEmpty() ? QStringLiteral("Ubicación seleccionada en el mapa") : referencia;
    datos["latitude"] = latPaciente;
    datos["longitude"] = lngPaciente;
    datos["latitud"] = latPaciente;
    datos["longitud"] = lngPaciente;
    datos["source"] = "SYSTEM";
    datos["created_at"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    setEnviando(true);
    emit pacienteListo(datos);

    // --- Ventana modal estilo TriageMe con fondo oscurecido ---
    QString colorBadge = "#2563EB";
    QString textoBadge = "NIVEL V - NO URGENTE";
    QString textoPrioridad = "Sin urgencia · Tiempo estimado de espera: 3 a 4 horas";
    QString textoIndicacion = "Acuda al área de atención del centro asistencial asignado.";

    switch (nivel) {
    case 1:
        colorBadge = "#DC2626";
        textoBadge = "NIVEL I - RESUCITACIÓN";
        textoPrioridad = "Prioridad crítica · Atención inmediata sin demora";
        textoIndicacion = "Diríjase de inmediato al área de emergencias del centro asignado.";
        break;
    case 2:
        colorBadge = "#F26B50";
        textoBadge = "NIVEL II - EMERGENCIA";
        textoPrioridad = "Prioridad alta · Atención recomendada en menos de 10 min";
        textoIndicacion = "Diríjase de inmediato al área de emergencias del centro asignado.";
        break;
    case 3:
        colorBadge = "#D97706";
        textoBadge = "NIVEL III - URGENTE";
        textoPrioridad = "Prioridad media · Atención recomendada en 30 a 60 min";
        textoIndicacion = "Acuda a la brevedad al área de emergencias del centro asignado.";
        break;
    case 4:
        colorBadge = "#16A34A";
        textoBadge = "NIVEL IV - POCO URGENTE";
        textoPrioridad = "Prioridad baja · Tiempo estimado de espera: 1 a 2 horas";
        break;
    default:
        break;
    }

    const QString nombreCentro = QString::fromStdString(resRuta.centro_recomendado.nombre);
    QString direccionCentro = "Mérida, Venezuela";
    const QJsonObject catalogoCentros = leerCatalogo(":/resources/data/centros.json");
    for (const QJsonValue& entrada : catalogoCentros.value("centers").toArray()) {
        const QJsonObject obj = entrada.toObject();
        if (obj.value("center_id").toInt() == resRuta.centro_recomendado.id ||
            obj.value("id").toInt() == resRuta.centro_recomendado.id) {
            const QString dir = obj.value("address").toString().trimmed();
            if (!dir.isEmpty()) {
                direccionCentro = dir;
            }
            break;
        }
    }
    if (direccionCentro == "Mérida, Venezuela") {
        if (nombreCentro.contains("IAHULA", Qt::CaseInsensitive) ||
            nombreCentro.contains("Andes", Qt::CaseInsensitive)) {
            direccionCentro = "Av. 16 de Septiembre, Mérida";
        } else if (nombreCentro.contains("Sor Juana", Qt::CaseInsensitive)) {
            direccionCentro = "Av. Las Américas, Mérida";
        } else if (nombreCentro.contains("El Llano", Qt::CaseInsensitive)) {
            direccionCentro = "Sector El Llano, Mérida";
        }
    }

    auto aRomano = [](int n) -> QString {
        switch (n) {
        case 1: return "I";
        case 2: return "II";
        case 3: return "III";
        case 4: return "IV";
        case 5: return "V";
        default: return QString::number(n);
        }
    };

    // Capa oscura sobre toda la ventana principal
    QWidget* ventanaBase = window() ? window() : this;
    const bool esMovil = UiResponsive::esModoMovil(ventanaBase);
    auto* overlay = new QWidget(ventanaBase);
    overlay->setObjectName("overlayModalTriaje");
    overlay->setAttribute(Qt::WA_StyledBackground, true);
    overlay->setStyleSheet("#overlayModalTriaje { background-color: rgba(15, 23, 42, 115); }");
    overlay->setGeometry(ventanaBase->rect());

    auto* layoutOverlay = new QVBoxLayout(overlay);
    layoutOverlay->setContentsMargins(esMovil ? 12 : 20, esMovil ? 12 : 20, esMovil ? 12 : 20, esMovil ? 12 : 20);
    layoutOverlay->setAlignment(Qt::AlignCenter);

    // Contenedor modal redondeado
    auto* modal = new QFrame(overlay);
    modal->setObjectName("modalTriaje");
    modal->setMinimumWidth(0);
    modal->setMaximumWidth(qMin(560, ventanaBase->width() - (esMovil ? 24 : 40)));
    modal->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    const int altoDisponible = qMax(280, ventanaBase->height() - (esMovil ? 24 : 40));
    modal->setMaximumHeight(altoDisponible);
    modal->setMinimumHeight(esMovil ? altoDisponible : qMin(560, altoDisponible));
    modal->setStyleSheet(
        "#modalTriaje { background-color: #F2FCF9; border-radius: 14px; border: 1.5px solid #CBECE6; }"
        "#modalTriaje QGroupBox {"
        "    background-color: rgba(255,255,255,0.55);"
        "    border: 1.5px solid #CBECE6;"
        "    border-radius: 12px;"
        "    margin-top: 12px;"
        "    padding: 18px 16px 14px 16px;"
        "}"
        "#modalTriaje QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    subcontrol-position: top left;"
        "    left: 14px;"
        "    padding: 0 8px;"
        "    color: #0D9488;"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "    background-color: #F2FCF9;"
        "}"
    );

    auto* layoutModal = new QVBoxLayout(modal);
    layoutModal->setContentsMargins(0, 0, 0, 0);
    layoutModal->setSpacing(0);

    // Barra superior ("Resultado de Triaje - TriageMe" + ×)
    auto* barraTitulo = new QFrame(modal);
    barraTitulo->setObjectName("barraTituloModal");
    barraTitulo->setStyleSheet(
        "#barraTituloModal {"
        "    background-color: #E8ECEC;"
        "    border-top-left-radius: 14px;"
        "    border-top-right-radius: 14px;"
        "    border-bottom: 1px solid #DCE3E3;"
        "}"
    );
    auto* layoutBarra = new QHBoxLayout(barraTitulo);
    layoutBarra->setContentsMargins(14, 8, 10, 8);

    auto* espaciadorIzq = new QWidget(barraTitulo);
    espaciadorIzq->setFixedWidth(24);
    espaciadorIzq->setStyleSheet("background: transparent;");

    auto* lblTituloModal = new QLabel("Resultado de Triaje - TriageMe", barraTitulo);
    lblTituloModal->setAlignment(Qt::AlignCenter);
    lblTituloModal->setStyleSheet(
        "color: #1E293B; font-size: 13px; font-weight: 600; background: transparent;");

    auto* btnX = new QPushButton("×", barraTitulo);
    btnX->setFixedSize(24, 24);
    btnX->setCursor(Qt::PointingHandCursor);
    btnX->setStyleSheet(
        "QPushButton { background: transparent; color: #334155; font-size: 18px; font-weight: bold; border: none; border-radius: 6px; }"
        "QPushButton:hover { background-color: rgba(15, 23, 42, 20); }");

    layoutBarra->addWidget(espaciadorIzq);
    layoutBarra->addWidget(lblTituloModal, 1);
    layoutBarra->addWidget(btnX);
    layoutModal->addWidget(barraTitulo);

    // Cuerpo del modal
    auto* cuerpo = new QWidget(modal);
    cuerpo->setMinimumWidth(0);
    cuerpo->setStyleSheet("background: transparent;");
    auto* layoutCuerpo = new QVBoxLayout(cuerpo);
    layoutCuerpo->setContentsMargins(esMovil ? 14 : 22, esMovil ? 12 : 16,
                                     esMovil ? 14 : 22, esMovil ? 16 : 22);
    layoutCuerpo->setSpacing(esMovil ? 12 : 14);

    // Recuadro 1: Clasificación de la Emergencia
    auto* grupoClasif = new QGroupBox("Clasificación de la Emergencia", cuerpo);
    auto* layoutClasif = new QVBoxLayout(grupoClasif);
    layoutClasif->setSpacing(10);

    auto* filaPildoras = new QHBoxLayout();
    filaPildoras->setSpacing(10);

    auto* lblBadgeNivel = new QLabel(textoBadge, grupoClasif);
    lblBadgeNivel->setAlignment(Qt::AlignCenter);
    lblBadgeNivel->setWordWrap(true);
    lblBadgeNivel->setMinimumWidth(0);
    lblBadgeNivel->setStyleSheet(QString(
        "background-color: %1; color: #FFFFFF; border-radius: 21px;"
        "padding: 10px 24px; font-size: 17px; font-weight: bold;").arg(colorBadge));

    filaPildoras->addStretch();
    filaPildoras->addWidget(lblBadgeNivel);
    filaPildoras->addStretch();

    auto* lblPrioridad = new QLabel(textoPrioridad, grupoClasif);
    lblPrioridad->setWordWrap(true);
    lblPrioridad->setStyleSheet("color: #1E293B; font-size: 13px; background: transparent;");

    layoutClasif->addLayout(filaPildoras);
    layoutClasif->addWidget(lblPrioridad);
    layoutCuerpo->addWidget(grupoClasif);

    // Recuadro 2: Centro de Salud Asignado
    auto* grupoCentro = new QGroupBox("Centro de Salud Asignado", cuerpo);
    auto* layoutCentro = new QVBoxLayout(grupoCentro);
    layoutCentro->setSpacing(6);

    auto* filaHospital = new QHBoxLayout();
    filaHospital->setSpacing(10);

    QPixmap pixPin(22, 22);
    pixPin.fill(Qt::transparent);
    {
        QPainter p(&pixPin);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(QColor("#26A69A"), 1.8));
        p.setBrush(Qt::NoBrush);
        QPainterPath path;
        path.moveTo(11, 20);
        path.cubicTo(11, 20, 4, 13.5, 4, 8.5);
        path.arcTo(4, 1.5, 14, 14, 180, -180);
        path.cubicTo(18, 13.5, 11, 20, 11, 20);
        p.drawPath(path);
        p.drawEllipse(QPointF(11, 8.5), 2.5, 2.5);
    }

    auto* lblPin = new QLabel(grupoCentro);
    lblPin->setPixmap(pixPin);
    lblPin->setFixedSize(22, 22);
    lblPin->setStyleSheet("background: transparent;");

    auto* lblNombreHospital = new QLabel(nombreCentro, grupoCentro);
    lblNombreHospital->setWordWrap(true);
    lblNombreHospital->setStyleSheet(
        "color: #0F172A; font-size: 15px; font-weight: bold; background: transparent;");

    filaHospital->addWidget(lblPin, 0, Qt::AlignTop);
    filaHospital->addWidget(lblNombreHospital, 1);
    layoutCentro->addLayout(filaHospital);

    auto* detallesCentro = new QVBoxLayout();
    detallesCentro->setContentsMargins(32, 0, 0, 0);
    detallesCentro->setSpacing(5);

    auto* lblDireccion = new QLabel(direccionCentro, grupoCentro);
    lblDireccion->setWordWrap(true);
    lblDireccion->setStyleSheet("color: #1E293B; font-size: 13px; background: transparent;");

    auto* lblDist = new QLabel(
        QString("Distancia estimada: %1 km").arg(distancia, 0, 'f', 1), grupoCentro);
    lblDist->setWordWrap(true);
    lblDist->setStyleSheet("color: #1E293B; font-size: 13px; background: transparent;");

    auto* lblCamas = new QLabel(
        QString("<span style='color:#22C55E; font-size:15px;'>●</span>  Nivel %1 · %2 camas disponibles")
            .arg(aRomano(resRuta.centro_recomendado.nivel_complejidad))
            .arg(resRuta.centro_recomendado.capacidad_disponible),
        grupoCentro);
    lblCamas->setWordWrap(true);
    lblCamas->setStyleSheet("color: #1E293B; font-size: 13px; background: transparent;");

    detallesCentro->addWidget(lblDireccion);
    detallesCentro->addWidget(lblDist);
    detallesCentro->addWidget(lblCamas);
    layoutCentro->addLayout(detallesCentro);
    layoutCuerpo->addWidget(grupoCentro);

    if (esMovil && (nivel == 1 || nivel == 2)) {
        auto* btnAmbulancia = new QPushButton("Llamar ambulancia (911)", cuerpo);
        btnAmbulancia->setIcon(QIcon(":/resources/ambulance.png"));
        btnAmbulancia->setIconSize(QSize(24, 24));
        btnAmbulancia->setMinimumHeight(48);
        btnAmbulancia->setCursor(Qt::PointingHandCursor);
        btnAmbulancia->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btnAmbulancia->setStyleSheet(
            "QPushButton { background-color: #DC2626; color: #FFFFFF; border: none;"
            "border-radius: 10px; font-size: 15px; font-weight: bold; padding: 10px 16px; }"
            "QPushButton:hover { background-color: #B91C1C; }"
            "QPushButton:pressed { background-color: #991B1B; }");
        connect(btnAmbulancia, &QPushButton::clicked, this, [this]() {
            if (!QDesktopServices::openUrl(QUrl(QStringLiteral("tel:911")))) {
                QMessageBox::warning(this, "No se pudo abrir el teléfono",
                                     "Abra la aplicación de teléfono y marque el 911.");
            }
        });
        layoutCuerpo->addWidget(btnAmbulancia);
    }

#ifdef HAVE_QR_FEATURES
    // Recuadro 3: Código QR de identificación
    auto* grupoQr = new QGroupBox("Código QR de Identificación", cuerpo);
    auto* layoutQr = new QVBoxLayout(grupoQr);
    layoutQr->setAlignment(Qt::AlignCenter);

    auto* widgetQr = new QrPacienteWidget(grupoQr);
    const int ladoMaxQr = esMovil ? 240 : 360;
    widgetQr->setMaximumSize(ladoMaxQr, ladoMaxQr);

    QStringList factoresQr;
    for (const std::string& id : idsFactoresActivos) {
        factoresQr.append(QString::fromStdString(id));
    }
    const QString areaQr = QString::fromStdString(resTriaje.categoria_ganadora).trimmed();
    const QString sintomasQr = etiquetasSintomas.join(" | ").trimmed();

    widgetQr->setDatosPaciente(
        nombre,
        apellido,
        edad,
        factoresQr.isEmpty() ? "Ninguno" : factoresQr.join(", "),
        areaQr.isEmpty() ? "General" : areaQr,
        sintomasQr.isEmpty() ? "Ninguno" : sintomasQr,
        nivel
    );

    layoutQr->addWidget(widgetQr);
    layoutCuerpo->addWidget(grupoQr);
#endif

    // Indicación inferior
    auto* lblIndicacion = new QLabel(textoIndicacion, cuerpo);
    lblIndicacion->setAlignment(Qt::AlignCenter);
    lblIndicacion->setWordWrap(true);
    lblIndicacion->setStyleSheet(
        "color: #64748B; font-size: 13px; padding: 2px 12px; background: transparent;");
    layoutCuerpo->addWidget(lblIndicacion);

    // Botones Cerrar y Aceptar
    auto* filaBotonesModal = new QBoxLayout(esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    filaBotonesModal->setSpacing(14);

    auto* btnCerrarModal = new QPushButton("Cerrar", cuerpo);
    btnCerrarModal->setMinimumHeight(44);
    btnCerrarModal->setCursor(Qt::PointingHandCursor);
    btnCerrarModal->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    btnCerrarModal->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #0F766E; border: 1.5px solid #0D9488;"
        "border-radius: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #F0FDFA; }"
        "QPushButton:pressed { background-color: #CCFBF1; }");

    auto* btnAceptarModal = new QPushButton("Aceptar", cuerpo);
    btnAceptarModal->setMinimumHeight(44);
    btnAceptarModal->setCursor(Qt::PointingHandCursor);
    btnAceptarModal->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    btnAceptarModal->setStyleSheet(
        "QPushButton { background-color: #0D9488; color: #FFFFFF; border: none;"
        "border-radius: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #0F766E; }"
        "QPushButton:pressed { background-color: #115E59; }");

    filaBotonesModal->addWidget(btnCerrarModal, 1);
    filaBotonesModal->addWidget(btnAceptarModal, 1);
    layoutCuerpo->addLayout(filaBotonesModal);

    auto* scrollCuerpo = new QScrollArea(modal);
    scrollCuerpo->setWidgetResizable(true);
    scrollCuerpo->setFrameShape(QFrame::NoFrame);
    scrollCuerpo->setMinimumWidth(0);
    scrollCuerpo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    scrollCuerpo->setStyleSheet("QScrollArea { background: transparent; border: none; }");
    scrollCuerpo->viewport()->setStyleSheet("background: transparent;");
    scrollCuerpo->setWidget(cuerpo);
    UiResponsive::configurarScroll(scrollCuerpo, esMovil);
    layoutModal->addWidget(scrollCuerpo, 1);
    layoutOverlay->addWidget(modal);

    // Mostrar modal y esperar a que presione Cerrar o Aceptar
    QEventLoop loopModal;
    bool aceptado = false;
    QPointer<QWidget> overlayGuard(overlay);

    connect(btnX, &QPushButton::clicked, &loopModal, &QEventLoop::quit);
    connect(btnCerrarModal, &QPushButton::clicked, &loopModal, &QEventLoop::quit);
    connect(btnAceptarModal, &QPushButton::clicked, &loopModal, [&aceptado, &loopModal]() {
        aceptado = true;
        loopModal.quit();
    });
    connect(overlay, &QObject::destroyed, &loopModal, &QEventLoop::quit);

    overlay->raise();
    overlay->show();
    loopModal.exec();

    if (overlayGuard) {
        delete overlayGuard;
    }
    if (!aceptado) {
        return;
    }
}

void FormularioPacienteWidget::aplicarEstilos() {
    setObjectName("FormularioPacienteWidget");
    setAttribute(Qt::WA_StyledBackground, true);

    auto* lblFondo = findChild<QLabel*>("lblFondoPaciente");
    if (lblFondo == nullptr) {
        lblFondo = new QLabel(this);
        lblFondo->setObjectName("lblFondoPaciente");
        UiResponsive::configurarFondoEscalado(lblFondo, ":/resources/fondo.png");
    }
    auto* opacidadFondo = lblFondo->graphicsEffect();
    if (opacidadFondo == nullptr) {
        auto* efecto = new QGraphicsOpacityEffect(lblFondo);
        efecto->setOpacity(0.25);
        lblFondo->setGraphicsEffect(efecto);
    }
    lblFondo->setGeometry(rect());
    UiResponsive::actualizarFondoEscalado(lblFondo);
    lblFondo->lower();

    setStyleSheet(
        "#FormularioPacienteWidget { background-color: #ECFAF7; }"
        "#FormularioPacienteWidget QLabel { background: transparent; color: #1E293B; }"
        "#FormularioPacienteWidget QLabel#tituloFormulario {"
        "  color: #0D9488; font-size: 26px; font-weight: 700; background: transparent; }"
        "#FormularioPacienteWidget QFrame#cajaAfectado, #FormularioPacienteWidget QFrame#cajaPersonales,"
        "#FormularioPacienteWidget QFrame#cajaUbicacion, #FormularioPacienteWidget QFrame#cajaRiesgos,"
        "#FormularioPacienteWidget QFrame#cajaClinico {"
        "  background-color: transparent; border: 1.5px solid #CBECE6; border-radius: 14px; }"
        "#FormularioPacienteWidget QLabel[tituloSeccion=\"true\"] {"
        "  color: #0D9488; font-size: 14px; font-weight: 700; background: transparent; border: none; }"
        "#FormularioPacienteWidget QLineEdit, #FormularioPacienteWidget QSpinBox {"
        "  background-color: #FFFFFF; color: #0F172A;"
        "  border: 1.5px solid #CBD5E1; border-radius: 10px;"
        "  padding: 8px 10px; min-height: 44px;"
        "}"
        "#FormularioPacienteWidget QLineEdit:focus, #FormularioPacienteWidget QSpinBox:focus {"
        "  border: 2px solid #0D9488; padding: 7px 9px;"
        "}"
        "#FormularioPacienteWidget QPushButton, #FormularioPacienteWidget QPushButton[selector=\"true\"] {"
        "  background-color: #FFFFFF; color: #1E293B;"
        "  border: 1.5px solid #CBD5E1; border-radius: 10px;"
        "  padding: 8px 14px; min-height: 44px; font-weight: 600;"
        "}"
        "#FormularioPacienteWidget QPushButton:hover, #FormularioPacienteWidget QPushButton[selector=\"true\"]:hover {"
        "  background-color: #F0FDFA; border: 1.5px solid #14B8A6; color: #0F766E;"
        "}"
        "#FormularioPacienteWidget QPushButton:checked, #FormularioPacienteWidget QPushButton[selector=\"true\"]:checked,"
        "#FormularioPacienteWidget QPushButton[selector=\"true\"]:checked:hover {"
        "  background-color: #CCFBF1; border: 2px solid #0D9488; color: #0F766E; font-weight: 700;"
        "}"
        "#FormularioPacienteWidget QPushButton:disabled, #FormularioPacienteWidget QPushButton[selector=\"true\"]:disabled {"
        "  background-color: #F1F5F9; color: #94A3B8; border: 1.5px solid #E2E8F0;"
        "}"
        "#FormularioPacienteWidget QPushButton#btnEvaluar, #FormularioPacienteWidget QPushButton[primario=\"true\"] {"
        "  background-color: #0D9488; color: #FFFFFF; border: none; font-weight: 700;"
        "}"
        "#FormularioPacienteWidget QPushButton#btnEvaluar:hover, #FormularioPacienteWidget QPushButton[primario=\"true\"]:hover {"
        "  background-color: #0F766E; border: none; color: #FFFFFF;"
        "}"
        "#FormularioPacienteWidget QPushButton#btnEvaluar:pressed, #FormularioPacienteWidget QPushButton[primario=\"true\"]:pressed {"
        "  background-color: #115E59; border: none; color: #FFFFFF;"
        "}"
        "#FormularioPacienteWidget QPushButton#btnEvaluar:disabled, #FormularioPacienteWidget QPushButton[primario=\"true\"]:disabled {"
        "  background-color: #94A3B8; color: #FFFFFF; border: none;"
        "}"
        "#FormularioPacienteWidget QScrollArea { background: transparent; border: none; }"
        "#FormularioPacienteWidget QWidget#contenidoFormulario, #FormularioPacienteWidget QWidget#contenedorScrollPaciente { background: transparent; }"
        "#FormularioPacienteWidget QWidget#contenedorCategorias, #FormularioPacienteWidget QWidget#contenedorSintomas { background: transparent; }"
        "#FormularioPacienteWidget QWidget#barraCategoriaSeleccionada {"
        "  background-color: #FFFFFF; border: 1.5px solid #CBECE6; border-radius: 10px;"
        "}"
        "#FormularioPacienteWidget QLabel#lblCategoriaSeleccionada {"
        "  color: #0D9488; font-weight: 700; background: transparent;"
        "}");

    for (auto* scroll : findChildren<QScrollArea*>()) {
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");
        if (scroll->viewport() != nullptr) {
            scroll->viewport()->setStyleSheet("background: transparent;");
            scroll->viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);
        }
        if (QWidget* contenedor = scroll->widget()) {
            contenedor->setStyleSheet("background: transparent;");
        }
    }

    const QString estiloBotonBlanco =
        "QPushButton, QPushButton[selector=\"true\"] {"
        "  background-color: #FFFFFF; color: #1E293B; border: 1.5px solid #CBD5E1; border-radius: 10px;"
        "  padding: 8px 14px; min-height: 44px; font-weight: 600; }"
        "QPushButton:hover, QPushButton[selector=\"true\"]:hover {"
        "  background-color: #F0FDFA; border: 1.5px solid #14B8A6; color: #0F766E; }"
        "QPushButton:checked, QPushButton[selector=\"true\"]:checked, QPushButton[selector=\"true\"]:checked:hover {"
        "  background-color: #CCFBF1; border: 2px solid #0D9488; color: #0F766E; font-weight: 700; }"
        "QPushButton:disabled, QPushButton[selector=\"true\"]:disabled {"
        "  background-color: #F1F5F9; color: #94A3B8; border: 1.5px solid #E2E8F0; }";

    for (auto* boton : findChildren<QPushButton*>()) {
        boton->setCursor(Qt::PointingHandCursor);
        boton->setAutoFillBackground(true);
        if (boton == btnEvaluar) {
            boton->setStyleSheet(
                "QPushButton#btnEvaluar {"
                "  background-color: #0D9488; color: #FFFFFF; border: none;"
                "  border-radius: 10px; min-height: 44px; padding: 10px 18px; font-weight: 700; }"
                "QPushButton#btnEvaluar:hover { background-color: #0F766E; border: none; color: #FFFFFF; }"
                "QPushButton#btnEvaluar:pressed { background-color: #115E59; border: none; color: #FFFFFF; }"
                "QPushButton#btnEvaluar:disabled { background-color: #94A3B8; color: #FFFFFF; border: none; }");
        } else {
            boton->setStyleSheet(estiloBotonBlanco);
        }
    }
}