#include "FormularioPacienteWidget.hpp"
#include "QrPacienteWidget.hpp"
#include <QButtonGroup>
#include <QDateTime>
#include <QFile>
#include <QFontMetrics>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QScrollArea>
#include <QScroller>
#include "FlowLayout.hpp"
#include <QSizePolicy>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QColor>
#include <QEventLoop>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointer>
#include "WidgetQr.hpp"



namespace {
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
}

FormularioPacienteWidget::FormularioPacienteWidget(QWidget* parent)
    : QWidget(parent) {
    cargarCatalogos();
    bosqueTriaje_.construirDesdeCategorias(catalogoCategorias);
    motorTriaje_ = std::make_unique<MotorTriaje>(bosqueTriaje_, factoresTriaje);
    configurarUI();
    aplicarEstilos();
    configurarGps();
    gestorCentros_.cargarCentros(centrosLocales());
    actualizarAsignacion();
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
    setObjectName("FormularioPacienteWidget");

 auto* lblFondo = new QLabel(this);
 lblFondo->setObjectName("lblFondoPaciente");
 lblFondo->setPixmap(QPixmap(":/resources/fondo.png"));
 lblFondo->setScaledContents(true);

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(0, 0, 0, 0);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setObjectName("scrollFormulario");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);
    QScroller::grabGesture(scrollArea->viewport(), QScroller::TouchGesture);

    auto* widgetContenido = new QWidget();
    widgetContenido->setObjectName("contenidoFormulario");
    widgetContenido->setMinimumWidth(0);
    layoutContenido = new QVBoxLayout(widgetContenido);
    layoutContenido->setContentsMargins(24, 20, 24, 20);
    layoutContenido->setSpacing(14);

    scrollArea->setStyleSheet("QScrollArea { background: transparent; border: none; }");
    scrollArea->viewport()->setStyleSheet("background: transparent;");
   widgetContenido->setStyleSheet("background: transparent;");

    auto* lblTitulo = new QLabel("Registro de Emergencia y Triaje", this);
    lblTitulo->setObjectName("tituloFormulario");
    lblTitulo->setAlignment(Qt::AlignCenter);
    lblTitulo->setWordWrap(true);
    layoutContenido->addWidget(lblTitulo);

    auto* cajaAfectado = new QGroupBox("¿Quién ha tenido la emergencia?", this);
    auto* chipsAfectado = new FlowLayout(cajaAfectado, 0, 8);
    grupoAfectado = new QButtonGroup(this);
    grupoAfectado->setExclusive(true);
    const QStringList opcionesAfectado{"Yo", "Un familiar", "Un desconocido"};
    for (int i = 0; i < opcionesAfectado.size(); ++i) {
        chipsAfectado->addWidget(
            crearChip(opcionesAfectado.at(i), cajaAfectado, grupoAfectado, i + 1));
    }
    layoutContenido->addWidget(cajaAfectado);

    auto* cajaPersonales = new QGroupBox("Datos Personales", this);
    auto* formPersonales = new QFormLayout(cajaPersonales);
    formPersonales->setSpacing(10);
    spinEdad = new QSpinBox(this);
    spinEdad->setRange(0, 120);
    txtNombre = new QLineEdit(this);
    txtApellido = new QLineEdit(this);

    auto* contenedorSexo = new QWidget(cajaPersonales);
    auto* chipsSexo = new FlowLayout(contenedorSexo, 0, 8);
    grupoSexo = new QButtonGroup(this);
    grupoSexo->setExclusive(true);
    chipsSexo->addWidget(crearChip("Femenino", contenedorSexo, grupoSexo, 1));
    chipsSexo->addWidget(crearChip("Masculino", contenedorSexo, grupoSexo, 2));

    formPersonales->addRow("Sexo:", contenedorSexo);
    formPersonales->addRow("Edad:", spinEdad);
    formPersonales->addRow("Nombre:", txtNombre);
    formPersonales->addRow("Apellido:", txtApellido);
    layoutContenido->addWidget(cajaPersonales);

    auto* cajaUbicacion = new QGroupBox("Ubicación de la emergencia", this);
    auto* layoutUbicacion = new QVBoxLayout(cajaUbicacion);
    layoutUbicacion->setSpacing(8);

    txtUbicacion = new QLineEdit(this);
    txtUbicacion->setPlaceholderText("Referencia textual (opcional): sector, calle o punto de referencia");
    btnUbicacion = new QPushButton("Detectar mi ubicación actual", this);
    layoutReferencia = new QHBoxLayout();
    layoutReferencia->setSpacing(8);
    layoutReferencia->addWidget(txtUbicacion, 1);
    layoutReferencia->addWidget(btnUbicacion);
    layoutUbicacion->addLayout(layoutReferencia);

    mapaSelector = new MapaSelectorWidget(cajaUbicacion);
    mapaSelector->setMinimumHeight(280);
    layoutUbicacion->addWidget(mapaSelector, 1);

    lblCoordenadas = new QLabel("Coordenadas seleccionadas: 8.589700, -71.156100", this);
    lblCoordenadas->setObjectName("coordenadasMapa");
    lblCoordenadas->setWordWrap(true);
    layoutUbicacion->addWidget(lblCoordenadas);

    lblUbicacionEstado = new QLabel(
        "Haga clic en el mapa, arrastre el marcador o busque una dirección para fijar la ubicación.", this);
    lblUbicacionEstado->setWordWrap(true);
    lblUbicacionEstado->setProperty("secundario", true);
    layoutUbicacion->addWidget(lblUbicacionEstado);
    layoutContenido->addWidget(cajaUbicacion);

    auto* cajaRiesgos = new QGroupBox("Paso 1 - Factores de Riesgo", this);
    auto* chipsRiesgos = new FlowLayout(cajaRiesgos, 0, 8);
    for (const auto& factor : factoresTriaje) {
        if (factor.esReglaEdad) {
            auto* lblRegla = new QLabel(
                QString::fromStdString(factor.nombre) +
                    QString(" (+%1 pts, se aplica automáticamente)").arg(factor.puntos),
                this);
            lblRegla->setWordWrap(true);
            lblRegla->setProperty("secundario", true);
            chipsRiesgos->addWidget(lblRegla);
        }
    }
    const QJsonObject riesgosDoc = leerCatalogo(":/resources/data/risk_factors.json");
    for (const QJsonValue& entrada : riesgosDoc.value("risk_factors").toArray()) {
        const QJsonObject factor = entrada.toObject();
        const QString id = factor.value("id").toString();
        const QString etiqueta = QString("%1 (+%2 pts)")
                                     .arg(factor.value("name").toString())
                                     .arg(factor.value("points").toInt());
        auto* chip = crearChip(etiqueta, cajaRiesgos);
        chip->setToolTip(factor.value("description").toString());
        const QJsonObject restricciones = factor.value("constraints").toObject();
        chip->setProperty("sexoRequerido", restricciones.value("sex").toString());
        chip->setProperty("edadMin", restricciones.value("min_age").toInt());
        chip->setProperty("edadMax", restricciones.value("max_age").toInt());
        checkFactores[id] = chip;
        chipsRiesgos->addWidget(chip);
        connect(chip, &QPushButton::toggled, this, [this](bool) { actualizarAsignacion(); });
    }
    layoutContenido->addWidget(cajaRiesgos);

    auto* cajaClinico = new QGroupBox("Paso 2 - Área y Síntomas", this);
    auto* layoutClinico = new QVBoxLayout(cajaClinico);
    layoutClinico->setSpacing(8);
    auto* etiquetaArea = new QLabel("Área principal de la emergencia:", cajaClinico);
    etiquetaArea->setWordWrap(true);
    etiquetaArea->setProperty("secundario", true);
    layoutClinico->addWidget(etiquetaArea);
    grupoCategoria = new QButtonGroup(this);
    grupoCategoria->setExclusive(true);
    auto* chipsCategoria = new FlowLayout(0, 8, 8);
    for (int id : bosqueTriaje_.categorias()) {
        chipsCategoria->addWidget(crearChip(
            QString::fromStdString(bosqueTriaje_.nombreCategoria(id)), cajaClinico, grupoCategoria, id));
    }
    layoutClinico->addLayout(chipsCategoria);

    lblGuiaSintomas = new QLabel("Seleccione un área o categoría para ver los síntomas relacionados.", this);
    lblGuiaSintomas->setWordWrap(true);
    lblGuiaSintomas->setProperty("secundario", true);
    layoutClinico->addWidget(lblGuiaSintomas);

    widgetSintomas = new QWidget(this);
    widgetSintomas->setObjectName("contenedorSintomas");
    layoutSintomas = new FlowLayout(widgetSintomas, 10, 8);
    layoutClinico->addWidget(widgetSintomas);
    widgetSintomas->hide();
    layoutContenido->addWidget(cajaClinico);

    auto* cajaAsignacion = new QGroupBox("Centro de Salud Asignado", this);
    cajaAsignacion->setObjectName("asignacionGroup");
    cajaAsignacion->setToolTip("Centro de Salud Asignado Automáticamente");
    auto* layoutAsignacion = new QVBoxLayout(cajaAsignacion);
    lblAsignacion = new QLabel("Seleccione un área, síntomas y una ubicación para ver la asignación.", this);
    lblAsignacion->setWordWrap(true);
    lblAsignacion->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layoutAsignacion->addWidget(lblAsignacion);
    layoutContenido->addWidget(cajaAsignacion);

    lblEstadoFormulario = new QLabel("", this);
    lblEstadoFormulario->setObjectName("estadoFormulario");
    lblEstadoFormulario->setAlignment(Qt::AlignCenter);
    lblEstadoFormulario->setWordWrap(true);
    layoutContenido->addWidget(lblEstadoFormulario);

    layoutBotones = new QHBoxLayout();
    layoutBotones->setSpacing(10);
    btnVolver = new QPushButton("⬅ Volver a Inicio", this);
    btnEvaluar = new QPushButton("Continuar", this);
    btnEvaluar->setProperty("primario", true);
    layoutBotones->addWidget(btnVolver);
    layoutBotones->addWidget(btnEvaluar);
    layoutContenido->addLayout(layoutBotones);
    layoutContenido->addStretch();

    scrollArea->setWidget(widgetContenido);
    layoutPrincipal->addWidget(scrollArea);

    connect(grupoSexo, &QButtonGroup::idClicked, this,
            [this](int) { verificarEmbarazo(); });
    connect(spinEdad, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &FormularioPacienteWidget::verificarEmbarazo);
    connect(grupoCategoria, &QButtonGroup::idClicked,
            this, &FormularioPacienteWidget::onCategoriaCambiada);
    connect(mapaSelector, &MapaSelectorWidget::ubicacionSeleccionada,
            this, &FormularioPacienteWidget::onUbicacionSeleccionada);
    connect(btnUbicacion, &QPushButton::clicked, this, &FormularioPacienteWidget::detectarUbicacion);
    connect(btnVolver, &QPushButton::clicked, this, &FormularioPacienteWidget::volverAlMain);
    connect(btnEvaluar, &QPushButton::clicked, this, &FormularioPacienteWidget::enviarFormulario);

    for (QWidget* campo : {static_cast<QWidget*>(spinEdad),
                           static_cast<QWidget*>(txtNombre),
                           static_cast<QWidget*>(txtApellido),
                           static_cast<QWidget*>(txtUbicacion)}) {
        campo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }
    for (QWidget* boton : {static_cast<QWidget*>(btnUbicacion),
                           static_cast<QWidget*>(btnVolver),
                           static_cast<QWidget*>(btnEvaluar)}) {
        boton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
    mapaSelector->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void FormularioPacienteWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);


    if (auto* lblFondo = findChild<QLabel*>("lblFondoPaciente")) {
        lblFondo->setGeometry(rect());
        lblFondo->lower();
    }

    const bool esMovil = width() < 768;
    if (auto* scroll = findChild<QScrollArea*>("scrollFormulario")) {
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setVerticalScrollBarPolicy(esMovil ? Qt::ScrollBarAlwaysOff
                                                   : Qt::ScrollBarAsNeeded);
    }
    for (auto* formulario : findChildren<QFormLayout*>()) {
        formulario->setRowWrapPolicy(esMovil ? QFormLayout::WrapAllRows : QFormLayout::DontWrapRows);
        formulario->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        formulario->setLabelAlignment(Qt::AlignLeft);
    }
    if (layoutContenido != nullptr) {
        layoutContenido->setContentsMargins(esMovil ? 16 : 24, 16, esMovil ? 16 : 24, 16);
        layoutContenido->setSpacing(esMovil ? 10 : 14);
    }
    const QBoxLayout::Direction direccion =
        esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    if (layoutReferencia != nullptr) {
        layoutReferencia->setDirection(direccion);
        btnUbicacion->setSizePolicy(esMovil ? QSizePolicy::Expanding : QSizePolicy::Preferred,
                                    QSizePolicy::Fixed);
    }
    if (layoutBotones != nullptr) {
        layoutBotones->setDirection(direccion);
        btnVolver->setSizePolicy(esMovil ? QSizePolicy::Expanding : QSizePolicy::Preferred,
                                 QSizePolicy::Fixed);
        btnEvaluar->setSizePolicy(esMovil ? QSizePolicy::Expanding : QSizePolicy::Preferred,
                                  QSizePolicy::Fixed);
    }

    ajustarEtiquetasChips();
}

void FormularioPacienteWidget::ajustarEtiquetasChips() {
    const bool esMovil = width() < 768;
    const int anchoTexto = qMax(140, width() - (esMovil ? 116 : 84));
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
    if (grupo != nullptr) {
        grupo->addButton(boton, id);
    }
    return boton;
}

void FormularioPacienteWidget::configurarGps() {
#ifdef HAVE_QT_POSITIONING
    fuenteGps = QGeoPositionInfoSource::createDefaultSource(this);
    if (fuenteGps == nullptr) {
        lblUbicacionEstado->setText("GPS no disponible en este equipo; al detectar se usará la ubicación por IP y podrá ajustarla en el mapa.");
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
#else
    lblUbicacionEstado->setText("GPS no disponible en esta compilación; al detectar se usará la ubicación por IP y podrá ajustarla en el mapa.");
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
    actualizarAsignacion();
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
    btnEvaluar->setText(cargando ? "Enviando…" : "Enviar a la cola del centro");
    lblEstadoFormulario->setText(cargando ? "Enviando datos a la API…" : ultimoEstado);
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

    actualizarAsignacion();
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
}

void FormularioPacienteWidget::onCategoriaCambiada(int id) {
    categoriaActual = id > 0 ? id : -1;
    reconstruirSintomas();
    opcionesCategoriaActual.clear();

    if (categoriaActual < 0) {
        lblGuiaSintomas->show();
        widgetSintomas->hide();
        actualizarAsignacion();
        return;
    }

    opcionesCategoriaActual = bosqueTriaje_.opcionesCategoria(categoriaActual);
    lblGuiaSintomas->hide();
    widgetSintomas->show();

    for (const OpcionSintoma& opcion : opcionesCategoriaActual) {
        auto* chip = crearChip(
            QString::fromStdString(opcion.etiqueta) +
                QString(" (+%1 pts)").arg(opcion.base_points),
            widgetSintomas);
        layoutSintomas->addWidget(chip);
        checkSintomas[opcion.id] = chip;
        connect(chip, &QPushButton::toggled, this, [this](bool) { actualizarAsignacion(); });
    }

    ajustarEtiquetasChips();
    actualizarAsignacion();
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
    lblUbicacionEstado->setText("Buscando señal GPS (máximo 2 segundos)…");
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
    lblUbicacionEstado->setText(QString("Ubicación GPS obtenida: %1, %2. Ajuste el pin si es necesario.")
                                    .arg(latPaciente, 0, 'f', 6)
                                    .arg(lngPaciente, 0, 'f', 6));
}
#endif

void FormularioPacienteWidget::fallbackUbicacionPorIp() {
    esperandoGps = false;
    lblUbicacionEstado->setText("GPS sin señal: estimando ubicación por IP…");

    QNetworkRequest solicitud(
        QUrl(QStringLiteral("http://ip-api.com/json/?fields=status,lat,lon,city")));
    solicitud.setRawHeader("Accept", "application/json");
    solicitud.setRawHeader("User-Agent", "TriageProject/1.0");

    auto centrarEnMerida = [this](const QString& motivo) {
        mapaSelector->setUbicacion(8.5897, -71.1561);
        lblUbicacionEstado->setText(
            motivo + " Se centró Mérida (8.5897, -71.1561); ajuste el pin con un clic.");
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
        const QString ciudad = datos.value("city").toString();
        lblUbicacionEstado->setText(QString("Ubicación aproximada por IP%1: %2, %3. Ajuste el pin con precisión.")
                                        .arg(ciudad.isEmpty() ? QString() : QString(" (%1)").arg(ciudad))
                                        .arg(latPaciente, 0, 'f', 6)
                                        .arg(lngPaciente, 0, 'f', 6));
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

    lblCoordenadas->setText(QString("Coordenadas seleccionadas: %1, %2")
                                .arg(latitud, 0, 'f', 6)
                                .arg(longitud, 0, 'f', 6));
    lblUbicacionEstado->setText(QString("Ubicación seleccionada: %1, %2")
                                    .arg(latitud, 0, 'f', 6)
                                    .arg(longitud, 0, 'f', 6));
    actualizarAsignacion();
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

void FormularioPacienteWidget::actualizarAsignacion() {
    ResultadoTriaje triaje;
    ResultadoEnrutamiento ruta;
    if (!calcularTriajeYCentro(triaje, ruta)) {
        lblAsignacion->setText("Seleccione un área, síntomas y una ubicación para ver la asignación.");
        return;
    }

    const QString nivel = QString::fromStdString(to_string(triaje.nivel_final));
    if (ruta.sin_centro_disponible) {
        lblAsignacion->setText(QString("Nivel de triaje: %1\nSin centro disponible para este nivel y ubicación.")
                                   .arg(nivel));
        return;
    }

    const double distancia = MotorEnrutamiento::distanciaKm(
        latPaciente, lngPaciente,
        ruta.centro_recomendado.latitud, ruta.centro_recomendado.longitud);
    lblAsignacion->setText(QString("Centro: %1\nDistancia estimada: %2 km\nNivel de triaje: %3")
                               .arg(QString::fromStdString(ruta.centro_recomendado.nombre))
                               .arg(distancia, 0, 'f', 1)
                               .arg(nivel));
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
    if (nombre.isEmpty() || apellido.isEmpty() || edad <= 0 ||
        grupoAfectado->checkedId() <= 0 || grupoSexo->checkedId() <= 0) {
        QMessageBox::warning(this, "Datos incompletos",
                             "Complete quién tuvo la emergencia, nombre, apellido, edad y sexo.");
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
    datos["created_at"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    ultimoEstado = QString("Triaje %1 (%2 pts) · Centro asignado: %3 · %4 km")
                       .arg(QString::fromStdString(to_string(resTriaje.nivel_final)))
                       .arg(puntaje)
                       .arg(QString::fromStdString(resRuta.centro_recomendado.nombre))
                       .arg(distancia, 0, 'f', 1);
    lblEstadoFormulario->setText(ultimoEstado);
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
    auto* overlay = new QWidget(ventanaBase);
    overlay->setObjectName("overlayModalTriaje");
    overlay->setAttribute(Qt::WA_StyledBackground, true);
    overlay->setStyleSheet("#overlayModalTriaje { background-color: rgba(15, 23, 42, 115); }");
    overlay->setGeometry(ventanaBase->rect());

    auto* layoutOverlay = new QVBoxLayout(overlay);
    layoutOverlay->setContentsMargins(20, 20, 20, 20);
    layoutOverlay->setAlignment(Qt::AlignCenter);

    // Contenedor modal redondeado
    auto* modal = new QFrame(overlay);
    modal->setObjectName("modalTriaje");
    modal->setFixedWidth(qBound(300, ventanaBase->width() - 40, 500));
    modal->setMaximumHeight(qMax(260, ventanaBase->height() - 40));
    modal->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    modal->setStyleSheet(
        "#modalTriaje { background-color: #F2FCF9; border-radius: 14px; border: 1px solid #D1EAE5; }"
        "#modalTriaje QGroupBox {"
        "    background-color: #F2FCF9;"
        "    border: 1.5px solid #C6EAE4;"
        "    border-radius: 12px;"
        "    margin-top: 12px;"
        "    padding: 18px 16px 14px 16px;"
        "}"
        "#modalTriaje QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    subcontrol-position: top left;"
        "    left: 14px;"
        "    padding: 0 8px;"
        "    color: #1E293B;"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "    background-color: #F2FCF9;"
        "}"
    );

    auto* sombraModal = new QGraphicsDropShadowEffect(modal);
    sombraModal->setBlurRadius(32);
    sombraModal->setOffset(0, 10);
    sombraModal->setColor(QColor(15, 23, 42, 95));
    modal->setGraphicsEffect(sombraModal);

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
    cuerpo->setStyleSheet("background: transparent;");
    auto* layoutCuerpo = new QVBoxLayout(cuerpo);
    layoutCuerpo->setContentsMargins(22, 16, 22, 22);
    layoutCuerpo->setSpacing(14);

    // Recuadro 1: Clasificación de la Emergencia
    auto* grupoClasif = new QGroupBox("Clasificación de la Emergencia", cuerpo);
    auto* layoutClasif = new QVBoxLayout(grupoClasif);
    layoutClasif->setSpacing(10);

    auto* filaPildoras = new QHBoxLayout();
    filaPildoras->setSpacing(10);

    auto* lblBadgeNivel = new QLabel(textoBadge, grupoClasif);
    lblBadgeNivel->setAlignment(Qt::AlignCenter);
    lblBadgeNivel->setStyleSheet(QString(
        "background-color: %1; color: #FFFFFF; border-radius: 17px;"
        "padding: 7px 16px; font-size: 13px; font-weight: bold;").arg(colorBadge));

    auto* lblPuntajeModal = new QLabel(
        QString("Puntaje: <b>%1</b> / 100 pts").arg(qMin(100, puntaje)), grupoClasif);
    lblPuntajeModal->setAlignment(Qt::AlignCenter);
    lblPuntajeModal->setStyleSheet(
        "background-color: #FFFFFF; color: #1E293B; border: 1px solid #CBD5E1;"
        "border-radius: 17px; padding: 6px 14px; font-size: 13px;");

    filaPildoras->addWidget(lblBadgeNivel);
    filaPildoras->addWidget(lblPuntajeModal);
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
    lblDist->setStyleSheet("color: #1E293B; font-size: 13px; background: transparent;");

    auto* lblCamas = new QLabel(
        QString("<span style='color:#22C55E; font-size:15px;'>●</span>  Nivel %1 · %2 camas disponibles")
            .arg(aRomano(resRuta.centro_recomendado.nivel_complejidad))
            .arg(resRuta.centro_recomendado.capacidad_disponible),
        grupoCentro);
    lblCamas->setStyleSheet("color: #1E293B; font-size: 13px; background: transparent;");

    detallesCentro->addWidget(lblDireccion);
    detallesCentro->addWidget(lblDist);
    detallesCentro->addWidget(lblCamas);
    layoutCentro->addLayout(detallesCentro);
    layoutCuerpo->addWidget(grupoCentro);

    // Recuadro 3: Código QR de identificación
    auto* grupoQr = new QGroupBox("Código QR de Identificación", cuerpo);
    auto* layoutQr = new QVBoxLayout(grupoQr);
    layoutQr->setAlignment(Qt::AlignCenter);

    auto* widgetQr = new QrPacienteWidget(grupoQr);

    int nivelNum = 5;
    if (textoBadge.contains("I -")) nivelNum = 1;
    else if (textoBadge.contains("II -")) nivelNum = 2;
    else if (textoBadge.contains("III -")) nivelNum = 3;
    else if (textoBadge.contains("IV -")) nivelNum = 4;

    QString factoresStr;
    for (const auto& [id, chk] : checkFactores) {
        if (chk->isChecked()) {
            if (!factoresStr.isEmpty()) factoresStr += ", ";
            factoresStr += id;
        }
    }

    QString sintomasStr;
    for (const auto& [id, chk] : checkSintomas) {
        if (chk->isChecked()) {
            if (!sintomasStr.isEmpty()) sintomasStr += ", ";
            sintomasStr += QString::number(id);
        }
    }

    widgetQr->setDatosPaciente(
        txtNombre->text().trimmed().isEmpty() ? "Sin Nombre" : txtNombre->text().trimmed(),
        txtApellido->text().trimmed().isEmpty() ? "Sin Apellido" : txtApellido->text().trimmed(),
        spinEdad->value(),
        factoresStr.isEmpty() ? "Ninguno" : factoresStr,
        QString("Categoria %1").arg(categoriaActual),
        sintomasStr.isEmpty() ? "Ninguno" : sintomasStr,
        nivelNum
    );

    layoutQr->addWidget(widgetQr);
    layoutCuerpo->addWidget(grupoQr);

    // Indicación inferior
    auto* lblIndicacion = new QLabel(textoIndicacion, cuerpo);
    lblIndicacion->setAlignment(Qt::AlignCenter);
    lblIndicacion->setWordWrap(true);
    lblIndicacion->setStyleSheet(
        "color: #64748B; font-size: 13px; padding: 2px 12px; background: transparent;");
    layoutCuerpo->addWidget(lblIndicacion);

    // Botones Cerrar y Aceptar
    auto* filaBotonesModal = new QHBoxLayout();
    filaBotonesModal->setSpacing(14);

    auto* btnCerrarModal = new QPushButton("Cerrar", cuerpo);
    btnCerrarModal->setMinimumHeight(44);
    btnCerrarModal->setCursor(Qt::PointingHandCursor);
    btnCerrarModal->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #1E293B; border: 1.5px solid #14B8A6;"
        "border-radius: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #F0FDFA; }"
        "QPushButton:pressed { background-color: #CCFBF1; }");

    auto* btnAceptarModal = new QPushButton("Aceptar", cuerpo);
    btnAceptarModal->setMinimumHeight(44);
    btnAceptarModal->setCursor(Qt::PointingHandCursor);
    btnAceptarModal->setStyleSheet(
        "QPushButton { background-color: #18B5A7; color: #FFFFFF; border: none;"
        "border-radius: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #0D9488; }"
        "QPushButton:pressed { background-color: #0F766E; }");

    filaBotonesModal->addWidget(btnCerrarModal, 1);
    filaBotonesModal->addWidget(btnAceptarModal, 1);
    layoutCuerpo->addLayout(filaBotonesModal);

    auto* scrollCuerpo = new QScrollArea(modal);
    scrollCuerpo->setWidgetResizable(true);
    scrollCuerpo->setFrameShape(QFrame::NoFrame);
    scrollCuerpo->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollCuerpo->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollCuerpo->setStyleSheet("QScrollArea { background: transparent; border: none; }");
    scrollCuerpo->viewport()->setStyleSheet("background: transparent;");
    scrollCuerpo->viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);
    QScroller::grabGesture(scrollCuerpo->viewport(), QScroller::TouchGesture);
    scrollCuerpo->setWidget(cuerpo);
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
    setStyleSheet("#FormularioPacienteWidget { background-color: #F8FCFC; }");

    auto* lblFondo = new QLabel(this);
    lblFondo->setObjectName("lblFondoPaciente");
    lblFondo->setPixmap(QPixmap(":/resources/fondo.png"));
    lblFondo->setScaledContents(true);

    auto* opacidadFondo = new QGraphicsOpacityEffect(this);
    opacidadFondo->setOpacity(0.25);
    lblFondo->setGraphicsEffect(opacidadFondo);
    lblFondo->setGeometry(rect());
    lblFondo->lower();

    for (auto* scroll : findChildren<QScrollArea*>()) {
        scroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");
        scroll->viewport()->setStyleSheet("background: transparent;");
        if (QWidget* contenedor = scroll->widget()) {
            contenedor->setObjectName("contenedorScrollPaciente");
            contenedor->setStyleSheet("#contenedorScrollPaciente { background: transparent; }");
        }
    }

    for (auto* boton : findChildren<QPushButton*>()) {
        boton->setCursor(Qt::PointingHandCursor);
    }

    btnVolver->setStyleSheet(
        "QPushButton {"
        "    background-color: #FFFFFF;"
        "    color: #0F766E;"
        "    border: 2px solid #0D9488;"
        "    border-radius: 10px;"
        "    padding: 12px 18px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover { background-color: #F0FDFA; }"
        "QPushButton:pressed { background-color: #CCFBF1; }"
    );

    // Botón "Enviar a la cola del centro" 
    btnEvaluar->setStyleSheet(
        "QPushButton {"
        "    background-color: #12C6B5;"
        "    color: #FFFFFF;"
        "    border: none;"
        "    border-radius: 10px;"
        "    padding: 12px 18px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover { background-color: #0D9488; }"
        "QPushButton:pressed { background-color: #0F766E; }"
        "QPushButton:disabled { background-color: #FDA4AF; color: #FFFFFF; }"
    );
}
