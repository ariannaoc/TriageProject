#include "FormularioPacienteWidget.hpp"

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

#include "FlowLayout.hpp"
#include <QSizePolicy>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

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

    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(0, 0, 0, 0);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setObjectName("scrollFormulario");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    auto* widgetContenido = new QWidget();
    widgetContenido->setObjectName("contenidoFormulario");
    layoutContenido = new QVBoxLayout(widgetContenido);
    layoutContenido->setContentsMargins(24, 20, 24, 20);
    layoutContenido->setSpacing(14);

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
    btnEvaluar = new QPushButton("Enviar a la cola del centro", this);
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

    const bool esMovil = width() < 680;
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
    const bool esMovil = width() < 680;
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
    for (const auto& [id, chk] : checkSintomas) {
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

    ultimoEstado = QString("Triaje %1 (%2 pts) · Centro asignado: %3 · %4 km")
                       .arg(QString::fromStdString(to_string(resTriaje.nivel_final)))
                       .arg(puntaje)
                       .arg(QString::fromStdString(resRuta.centro_recomendado.nombre))
                       .arg(distancia, 0, 'f', 1);
    lblEstadoFormulario->setText(ultimoEstado);
    setEnviando(true);
    emit pacienteListo(datos);
}

void FormularioPacienteWidget::aplicarEstilos() {
    setAttribute(Qt::WA_StyledBackground, true);
    for (auto* boton : findChildren<QPushButton*>()) {
        boton->setCursor(Qt::PointingHandCursor);
    }
}
