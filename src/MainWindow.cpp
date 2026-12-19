#include "MainWindow.hpp"
#ifdef HAVE_QR_FEATURES
#include "DialogoIngresoQr.hpp"
#include "QrPacienteWidget.hpp"
#endif
#include "ApiClient.hpp"
#include "DialogoIngresoPaciente.hpp"
#include "VistaMain.hpp"
#include "BarraOcupacionWidget.hpp"
#include "PanelKpi3Widget.hpp"
#include "PanelKpi7Widget.hpp"
#include "UiResponsive.hpp"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QCryptographicHash>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QGraphicsDropShadowEffect>
#include <QHideEvent>
#include <QShowEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QShortcut>
#include <QStringList>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

#include "FlowLayout.hpp"

#include <algorithm>

namespace {

void configurarFondoScroll(QScrollArea* area, const QColor& color) {
    if (area == nullptr) {
        return;
    }
    QPalette paleta = area->palette();
    paleta.setColor(QPalette::Window, color);
    area->setPalette(paleta);
    if (QWidget* viewport = area->viewport()) {
        QPalette paletaViewport = viewport->palette();
        paletaViewport.setColor(QPalette::Window, color);
        viewport->setPalette(paletaViewport);
        viewport->setAutoFillBackground(true);
    }
}

QFrame* crearTarjeta(QWidget* parent) {
    auto* tarjeta = new QFrame(parent);
    tarjeta->setObjectName("tarjeta");
    tarjeta->setFrameShape(QFrame::NoFrame);

    auto* sombra = new QGraphicsDropShadowEffect(tarjeta);
    sombra->setBlurRadius(18);
    sombra->setOffset(0, 4);
    sombra->setColor(QColor(15, 23, 42, 26));
    tarjeta->setGraphicsEffect(sombra);
    return tarjeta;
}

QLabel* crearBadge(QWidget* parent, const QString& texto, const QString& objectName) {
    auto* badge = new QLabel(texto, parent);
    badge->setObjectName(objectName);
    badge->setAlignment(Qt::AlignCenter);
    badge->setWordWrap(true);
    badge->setMinimumWidth(0);
    return badge;
}

QFrame* crearTarjetaKpi(const QString& titulo, const QString& valor, QWidget* parent, QLabel*& etiquetaValor) {
    auto* tarjeta = crearTarjeta(parent);
    tarjeta->setMinimumWidth(0);
    tarjeta->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    auto* layout = new QVBoxLayout(tarjeta);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(4);

    auto* lblTitulo = new QLabel(titulo, tarjeta);
    lblTitulo->setObjectName("tituloKpi");
    lblTitulo->setWordWrap(true);
    etiquetaValor = new QLabel(valor, tarjeta);
    etiquetaValor->setObjectName("valorKpi");
    etiquetaValor->setWordWrap(true);

    layout->addWidget(lblTitulo);
    layout->addWidget(etiquetaValor);
    return tarjeta;
}

QString nivelRomano(int nivel) {
    static const QStringList nombres{"I", "II", "III", "IV", "V"};
    if (nivel < 1 || nivel > 5) {
        return "-";
    }
    return nombres.at(nivel - 1);
}

QString resumirSintomas(const QString& sintomas) {
    if (sintomas.size() <= 70) {
        return sintomas;
    }
    return sintomas.left(67) + "...";
}

QString nombreVisiblePaciente(const QString& nombre, const QString& apellido) {
    const QString completo = QString("%1 %2").arg(nombre, apellido).trimmed();
    return completo.isEmpty() ? QStringLiteral("Paciente sin nombre") : completo;
}

bool esNombreQrNoInformado(const QString& texto) {
    const QString limpio = texto.trimmed();
    return limpio.isEmpty() || limpio.compare("N/A", Qt::CaseInsensitive) == 0;
}

QString claveIdentidadPaciente(const PacienteTemp& paciente) {
    return QString("%1|%2|%3|%4|%5|%6|%7|%8|%9")
        .arg(paciente.id)
        .arg(paciente.createdAt)
        .arg(paciente.cedula)
        .arg(paciente.firstName)
        .arg(paciente.lastName)
        .arg(paciente.age)
        .arg(paciente.triageLevel)
        .arg(paciente.triageScore)
        .arg(paciente.symptoms);
}

QString etiquetaNivelTriaje(int nivel) {
    switch (nivel) {
    case 1: return "NIVEL I - RESUCITACIÓN";
    case 2: return "NIVEL II - EMERGENCIA";
    case 3: return "NIVEL III - URGENTE";
    case 4: return "NIVEL IV - POCO URGENTE";
    case 5: return "NIVEL V - NO URGENTE";
    default: return "NIVEL DE TRIAJE DESCONOCIDO";
    }
}

QString colorNivelTriaje(int nivel) {
    switch (nivel) {
    case 1: return "#DC2626";
    case 2: return "#F26B50";
    case 3: return "#D97706";
    case 4: return "#16A34A";
    case 5: return "#2563EB";
    default: return "#64748B";
    }
}

QIcon crearIconoDoble(const QString& rutaA, const QString& rutaB, int lado = 18, int separacion = 4) {
    const QPixmap pixA(rutaA);
    const QPixmap pixB(rutaB);
    if (pixA.isNull() || pixB.isNull()) {
        return QIcon(pixA.isNull() ? pixB : pixA);
    }

    QPixmap combinado(lado * 2 + separacion, lado);
    combinado.fill(Qt::transparent);
    QPainter painter(&combinado);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.drawPixmap(0, 0, pixA.scaled(lado, lado, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    painter.drawPixmap(lado + separacion, 0,
                       pixB.scaled(lado, lado, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    painter.end();
    return QIcon(combinado);
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent),
    centerIdActual(-1), operacionDashboardEnCurso(false) {
    setWindowTitle("TriageMe - Sistema de Triage para Centros de Salud");
    resize(1180, 760);

    api = new ApiClient(this);
    precargarCentrosMerida();

    pilaVistas = new QStackedWidget(this);
    setCentralWidget(pilaVistas);

    configurarVistaMain();
    configurarVistaPacientePlaceholder();
    vistaModuloPaciente->setApiClient(api);

    vistaLoginCentro = new LoginWidget(api, &arbolCentros, this);
    scrollLogin = new QScrollArea(this);
    scrollLogin->setObjectName("scrollLogin");
    scrollLogin->setWidgetResizable(true);
    scrollLogin->setFrameShape(QFrame::NoFrame);
    scrollLogin->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollLogin->setWidget(vistaLoginCentro);
    configurarFondoScroll(scrollLogin, QColor("#F8FCFC"));
    configurarScrollTactil(scrollLogin);
    pilaVistas->addWidget(scrollLogin);

    configurarVistaDashboardPlaceholder();

    temporizadorPendientes = new QTimer(this);
    temporizadorPendientes->setInterval(5000);
    connect(temporizadorPendientes, &QTimer::timeout,
            this, &MainWindow::consultarPendientesPeriodico);

    temporizadorCierreAlerta = new QTimer(this);
    temporizadorCierreAlerta->setSingleShot(true);
    temporizadorCierreAlerta->setInterval(8000);
    connect(temporizadorCierreAlerta, &QTimer::timeout,
            this, &MainWindow::cerrarAlertaPacienteActual);

    connect(pilaVistas, &QStackedWidget::currentChanged, this,
            [this](int) { actualizarMonitoreoPendientes(); });
    connect(qApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState) { actualizarMonitoreoPendientes(); });

    connect(vistaLoginCentro, &LoginWidget::volverAlMain, this, [this]() {
        volverAInicio();
    });

    connect(vistaLoginCentro, &LoginWidget::loginExitoso, this, &MainWindow::onLoginOk);

    connect(api, &ApiClient::centersLoaded, this, &MainWindow::onCentrosCargados);
    connect(api, &ApiClient::pendingLoaded, this, &MainWindow::onPendientesCargados);
    connect(api, &ApiClient::admittedLoaded, this, &MainWindow::onAdmitidosCargados);
    connect(api, &ApiClient::healthOk, this, [this]() {
        if (centerIdActual <= 0) {
            lblEstadoDashboard->setText("API disponible.");
        }
    });
    connect(api, &ApiClient::operationOk, this, &MainWindow::onOperationOk);
    connect(api, &ApiClient::duplicatePatient, this, &MainWindow::onDuplicatePatient);
    connect(api, &ApiClient::failed, this, &MainWindow::onRequestFailed);

    connect(vistaModuloPaciente, &FormularioPacienteWidget::pacienteListo,
            this, &MainWindow::enviarPaciente);

    pilaVistas->setCurrentWidget(vistaMain);
    qApp->installEventFilter(this);
    api->health();
    api->fetchCenters();

    auto* atajoMovil = new QShortcut(QKeySequence("Ctrl+M"), this);
    atajoMovil->setContext(Qt::ApplicationShortcut);
    connect(atajoMovil, &QShortcut::activated, this, [this]() {
        const bool irAMovil = width() > 500;
        if (isMaximized()) {
            showNormal();
            QTimer::singleShot(50, this, [this, irAMovil]() {
                resize(irAMovil ? QSize(390, 844) : QSize(1180, 760));
            });
        } else {
            resize(irAMovil ? QSize(390, 844) : QSize(1180, 760));
        }
    });
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);

    const bool esMovil = UiResponsive::esModoMovil(this);
    const QBoxLayout::Direction direccion =
        esMovil ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    if (layCabecera != nullptr) {
        layCabecera->setDirection(direccion);
        layCabecera->setSpacing(esMovil ? 12 : 20);
    }
    if (cabeceraTabla != nullptr) {
        cabeceraTabla->setDirection(direccion);
        cabeceraTabla->setSpacing(esMovil ? 8 : 12);
        cabeceraTabla->setStretch(2, esMovil ? 0 : 1);
    }
    if (layoutDashboard != nullptr) {
        const int margen = esMovil ? 14 : 24;
        layoutDashboard->setContentsMargins(margen, margen, margen, margen);
        layoutDashboard->setSpacing(esMovil ? 12 : 16);
    }
#ifdef HAVE_QR_FEATURES
    if (btnEscanearQr != nullptr) {
        btnEscanearQr->setVisible(esMovil);
    }
#endif

    // La barra vertical se muestra solo cuando el contenido desborda, como en
    // la versión estable; no se capturan eventos táctiles ni se usa QScroller.
    const bool cambioModo = !modoMovilInicializado || esMovil != ultimoModoMovil;
    if (cambioModo) {
        for (auto* area : findChildren<QScrollArea*>()) {
            UiResponsive::configurarScroll(area, esMovil);
        }
        if (tablaPendientes != nullptr) {
            UiResponsive::configurarScroll(tablaPendientes, esMovil);
            aplicarModoResponsivoTabla(esMovil);
        }
        modoMovilInicializado = true;
        ultimoModoMovil = esMovil;
    }
    if (auto* overlay = findChild<QWidget*>("overlayModalTriaje")) {
        overlay->setGeometry(rect());
    }
    actualizarPosicionAlertaPaciente();
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    actualizarMonitoreoPendientes();
}

void MainWindow::hideEvent(QHideEvent* event) {
    QMainWindow::hideEvent(event);
    actualizarMonitoreoPendientes();
}

void MainWindow::changeEvent(QEvent* event) {
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange ||
        event->type() == QEvent::ActivationChange) {
        actualizarMonitoreoPendientes();
    }
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    Q_UNUSED(watched);

    bool esAtras = false;
    if (event->type() == QEvent::KeyPress) {
        const auto* tecla = static_cast<QKeyEvent*>(event);
        esAtras = tecla->key() == Qt::Key_Back ||
                  (tecla->key() == Qt::Key_Left &&
                   tecla->modifiers().testFlag(Qt::AltModifier));
    } else if (event->type() == QEvent::MouseButtonPress) {
        const auto* clic = static_cast<QMouseEvent*>(event);
        esAtras = clic->button() == Qt::BackButton;
    }

    if (!esAtras) {
        return QMainWindow::eventFilter(watched, event);
    }

    // Primero cerrar modales nativos (diálogos de KPIs, mensajes, etc.).
    if (QWidget* modal = QApplication::activeModalWidget()) {
        if (auto* dialogo = qobject_cast<QDialog*>(modal)) {
            dialogo->reject();
        } else {
            modal->close();
        }
        return true;
    }

    // Luego el modal de resultado, que es un overlay propio (no QDialog).
    if (QWidget* overlay = findChild<QWidget*>("overlayModalTriaje")) {
        if (overlay->isVisible()) {
            overlay->deleteLater();
            return true;
        }
    }

    volverAtras();
    return true;
}

void MainWindow::navegarA(QWidget* destino) {
    if (destino == nullptr || destino == pilaVistas->currentWidget()) {
        return;
    }
    if (QWidget* actual = pilaVistas->currentWidget()) {
        historialNavegacion.append(actual);
    }
    pilaVistas->setCurrentWidget(destino);
}

void MainWindow::volverAInicio() {
    historialNavegacion.clear();
    if (pilaVistas->currentWidget() != vistaMain) {
        pilaVistas->setCurrentWidget(vistaMain);
    }
}

void MainWindow::volverAtras() {
    while (!historialNavegacion.isEmpty()) {
        QWidget* anterior = historialNavegacion.takeLast();
        if (anterior == nullptr) {
            continue;
        }
        pilaVistas->setCurrentWidget(anterior);
        return;
    }
    // Sin historial: evitar cerrar o salir de la aplicación; volver al inicio.
    if (pilaVistas->currentWidget() != vistaMain) {
        pilaVistas->setCurrentWidget(vistaMain);
    }
}

void MainWindow::configurarScrollTactil(QScrollArea* area) {
    UiResponsive::configurarScroll(area, UiResponsive::esModoMovil(area));
}

void MainWindow::precargarCentrosMerida() {
    QString hashDefault = QString(QCryptographicHash::hash("1234", QCryptographicHash::Sha256).toHex());

    arbolCentros.insert({"iahula", hashDefault.toStdString(),
                         "IAHULA - Hospital Universitario de Los Andes", "Hospital Tipo IV", 1, 150});
    arbolCentros.insert({"sorjuana", hashDefault.toStdString(),
                         "Hospital Sor Juana Inés de la Cruz", "Hospital Tipo III", 2, 60});
    arbolCentros.insert({"elllano", hashDefault.toStdString(),
                         "Ambulatorio Urbano Tipo III El Llano", "Ambulatorio Urbano III", 3, 25});
}

void MainWindow::configurarVistaMain() {
    auto* v = new VistaMain(this);
    vistaMain = v;

    connect(v, &VistaMain::pacienteClicked, this, [this]() {
        navegarA(vistaModuloPaciente);
    });
    connect(v, &VistaMain::centroClicked, this, [this]() {
        navegarA(scrollLogin);
    });
    auto* scrollMain = new QScrollArea(this);
    scrollMain->setObjectName("scrollMain");
    scrollMain->setWidgetResizable(true);
    scrollMain->setFrameShape(QFrame::NoFrame);
    scrollMain->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollMain->setWidget(v);
    configurarFondoScroll(scrollMain, QColor("#F8FAFC"));
    configurarScrollTactil(scrollMain);

    vistaMain = scrollMain;
    pilaVistas->addWidget(vistaMain);
}

void MainWindow::configurarVistaPacientePlaceholder() {
    vistaModuloPaciente = new FormularioPacienteWidget(this);

    connect(vistaModuloPaciente, &FormularioPacienteWidget::volverAlMain, this, [this]() {
        volverAInicio();
    });

    pilaVistas->addWidget(vistaModuloPaciente);
}

void MainWindow::configurarVistaDashboardPlaceholder() {
    vistaDashboardCentro = new QWidget(this);
    vistaDashboardCentro->setObjectName("vistaDashboard");
    vistaDashboardCentro->setAttribute(Qt::WA_StyledBackground, true);
    vistaDashboardCentro->setMinimumWidth(0);

    layoutDashboard = new QVBoxLayout(vistaDashboardCentro);
    layoutDashboard->setContentsMargins(24, 24, 24, 24);
    layoutDashboard->setSpacing(16);

    auto* cabecera = crearTarjeta(vistaDashboardCentro);
    layCabecera = new QHBoxLayout(cabecera);
    layCabecera->setContentsMargins(20, 18, 20, 18);
    layCabecera->setSpacing(20);

    auto* bloqueTitulo = new QVBoxLayout();
    bloqueTitulo->setSpacing(8);
    lblTituloDashboard = new QLabel("Dashboard del Centro de Salud", cabecera);
    lblTituloDashboard->setObjectName("tituloCentro");
    lblTituloDashboard->setWordWrap(true);
    lblDetalleCentroDashboard = new QLabel("Gestión de triaje y ocupación en tiempo real", cabecera);
    lblDetalleCentroDashboard->setObjectName("subtituloCentro");
    lblDetalleCentroDashboard->setWordWrap(true);

    auto* badges = new FlowLayout();
    badges->setSpacing(8);
    badgeCategoria = crearBadge(cabecera, "Categoría: -", "badgeNeutro");
    badgeNivelMax = crearBadge(cabecera, "Nivel Máx MPPS: -", "badgeNeutro");
    badgeCamas = crearBadge(cabecera, "Camas disponibles: -", "badgeNeutro");
    badges->addWidget(badgeCategoria);
    badges->addWidget(badgeNivelMax);
    badges->addWidget(badgeCamas);

    bloqueTitulo->addWidget(lblTituloDashboard);
    bloqueTitulo->addWidget(lblDetalleCentroDashboard);
    bloqueTitulo->addLayout(badges);

    auto* bloqueCapacidad = new QVBoxLayout();
    bloqueCapacidad->setSpacing(10);
    barraOcupacion = new BarraOcupacionWidget(cabecera);
    barraOcupacion->setMinimumWidth(0);

    auto* accionesRapidas = new FlowLayout();
    accionesRapidas->setSpacing(8);
    btnActualizarPendientes = new QPushButton("Actualizar lista", cabecera);
#ifdef HAVE_QR_FEATURES
    btnEscanearQr = new QPushButton("Escanear QR", this);
    btnEscanearQr->setIcon(QIcon(":/resources/scan_icon.png"));
    btnEscanearQr->setIconSize(QSize(20, 20));
    btnEscanearQr->setVisible(UiResponsive::esModoMovil(this));
    connect(btnEscanearQr, &QPushButton::clicked, this, &MainWindow::abrirDialogoQr);
#endif
    btnActualizarPendientes->setObjectName("btnActualizar");
    btnActualizarPendientes->setProperty("primario", true);
    btnVerTodosKpis = new QPushButton("Ver todos los KPIs", cabecera);
    btnVerTodosKpis->setObjectName("btnKpis");
    auto* btnCerrarSesion = new QPushButton("Cerrar sesión", cabecera);
    btnCerrarSesion->setObjectName("btnSalir");
    accionesRapidas->addWidget(btnActualizarPendientes);
#ifdef HAVE_QR_FEATURES
    accionesRapidas->addWidget(btnEscanearQr);
#endif
    accionesRapidas->addWidget(btnVerTodosKpis);
    accionesRapidas->addWidget(btnCerrarSesion);

    bloqueCapacidad->addWidget(barraOcupacion);
    bloqueCapacidad->addLayout(accionesRapidas);

    layCabecera->addLayout(bloqueTitulo, 1);
    layCabecera->addLayout(bloqueCapacidad, 0);
    layoutDashboard->addWidget(cabecera);

    auto* filaKpis = new FlowLayout();
    filaKpis->setSpacing(16);
    filaKpis->addWidget(crearTarjetaKpi("Pacientes en espera", "0", vistaDashboardCentro,
                                        lblKpiPendientes));
    filaKpis->addWidget(crearTarjetaKpi("Pacientes ingresados", "0", vistaDashboardCentro,
                                        lblKpiIngresados));
    filaKpis->addWidget(crearTarjetaKpi("Camas disponibles", "0", vistaDashboardCentro,
                                        lblKpiCamas));
    filaKpis->addWidget(crearTarjetaKpi("Nivel urgente predominante", "-", vistaDashboardCentro,
                                        lblKpiUrgencia));
    layoutDashboard->addLayout(filaKpis);

    auto* tarjetaTabla = crearTarjeta(vistaDashboardCentro);
    tarjetaTabla->setMinimumWidth(0);
    auto* layTabla = new QVBoxLayout(tarjetaTabla);
    layTabla->setContentsMargins(20, 16, 20, 16);
    layTabla->setSpacing(12);

    cabeceraTabla = new QHBoxLayout();
    cabeceraTabla->setSpacing(12);
    auto* tituloTabla = new QLabel("Pacientes del Centro", tarjetaTabla);
    tituloTabla->setObjectName("tituloTarjeta");
    tituloTabla->setWordWrap(true);
    lblEstadoDashboard = new QLabel("Sin pacientes cargados", tarjetaTabla);
    lblEstadoDashboard->setObjectName("subtituloCentro");
    lblEstadoDashboard->setWordWrap(true);

    grupoFiltro = new QButtonGroup(this);
    grupoFiltro->setExclusive(true);
    auto* filtros = new FlowLayout();
    filtros->setSpacing(8);
    auto crearFiltro = [this, tarjetaTabla, filtros](const QString& texto, int id) {
        auto* boton = new QPushButton(texto, tarjetaTabla);
        boton->setProperty("selector", true);
        boton->setCheckable(true);
        boton->setCursor(Qt::PointingHandCursor);
        grupoFiltro->addButton(boton, id);
        filtros->addWidget(boton);
        return boton;
    };
    crearFiltro("Todos", 0)->setChecked(true);
    crearFiltro("En espera", 1);
    crearFiltro("Ingresados", 2);

    cabeceraTabla->addWidget(tituloTabla);
    cabeceraTabla->addWidget(lblEstadoDashboard);
    cabeceraTabla->addStretch(1);
    cabeceraTabla->addLayout(filtros);
    layTabla->addLayout(cabeceraTabla);

    tablaPendientes = new QTableWidget(tarjetaTabla);
    tablaPendientes->setObjectName("tablaPacientes");
    tablaPendientes->setMinimumWidth(0);
    tablaPendientes->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tablaPendientes->setColumnCount(9);
    tablaPendientes->setHorizontalHeaderLabels({
        "ID", "Cédula", "Paciente", "Edad", "Nivel", "Puntaje",
        "Síntomas", "Estado", "Acciones"
    });
    tablaPendientes->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaPendientes->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaPendientes->setAlternatingRowColors(true);
    tablaPendientes->setShowGrid(false);
    tablaPendientes->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    tablaPendientes->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    tablaPendientes->verticalHeader()->setVisible(false);
    tablaPendientes->verticalHeader()->setDefaultSectionSize(68);
    tablaPendientes->horizontalHeader()->setHighlightSections(false);
    for (int columna : {0, 3, 4, 5, 7}) {
        tablaPendientes->horizontalHeader()->setSectionResizeMode(columna, QHeaderView::ResizeToContents);
    }
    for (int columna : {1, 2, 6}) {
        tablaPendientes->horizontalHeader()->setSectionResizeMode(columna, QHeaderView::Stretch);
    }
    tablaPendientes->horizontalHeader()->setSectionResizeMode(columnaAcciones, QHeaderView::Fixed);
    tablaPendientes->setColumnWidth(columnaAcciones, 196);
    QPalette paletaTabla = tablaPendientes->palette();
    paletaTabla.setColor(QPalette::AlternateBase, QColor("#F8FAFC"));
    tablaPendientes->setPalette(paletaTabla);
    layTabla->addWidget(tablaPendientes, 1);

    layoutDashboard->addWidget(tarjetaTabla, 1);

    scrollDashboard = new QScrollArea(this);
    scrollDashboard->setObjectName("scrollDashboard");
    scrollDashboard->setFrameShape(QFrame::NoFrame);
    scrollDashboard->setWidgetResizable(true);
    scrollDashboard->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollDashboard->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollDashboard->setWidget(vistaDashboardCentro);
    configurarFondoScroll(scrollDashboard, QColor("#F8FAFC"));
    configurarScrollTactil(scrollDashboard);
    UiResponsive::configurarScroll(tablaPendientes, UiResponsive::esModoMovil(this));

    connect(btnActualizarPendientes, &QPushButton::clicked, this, &MainWindow::refrescarPendientes);
    connect(btnVerTodosKpis, &QPushButton::clicked, this, &MainWindow::mostrarDialogoKpis);
    connect(btnCerrarSesion, &QPushButton::clicked, this, [this]() {
        volverAInicio();
    });
    connect(grupoFiltro, &QButtonGroup::idClicked, this,
            [this](int) { aplicarFiltroTabla(); });

    aplicarModoResponsivoTabla(UiResponsive::esModoMovil(this));
    pilaVistas->addWidget(scrollDashboard);
}


void MainWindow::onLoginOk(const SesionCentro& sesion) {
    sesionActual = sesion;
    centerIdActual = sesion.centerId;
    capacidadDisponibleActual = sesion.capacity;
    clavesPendientesConocidas.clear();
    primeraCargaPendientes = true;
    consultaPendientesEnCurso = false;
    colaAlertasPaciente.clear();
    cerrarAlertaPacienteActual();
    pendientesActuales.clear();
    admitidosActuales.clear();
    reconstruirTablaPacientes();
    actualizarKpis();
    actualizarBarraOcupacion();

    lblTituloDashboard->setText(sesion.centerName);
    badgeCategoria->setText(QString("Categoría: %1").arg(sesion.centerType));
    badgeNivelMax->setText(QString("Nivel Máx MPPS: Nivel %1").arg(sesion.maxLevel));
    badgeCamas->setText(QString("Camas disponibles: %1").arg(capacidadDisponibleActual));
    lblKpiCamas->setText(QString::number(capacidadDisponibleActual));

    historialNavegacion.clear();
    historialNavegacion.append(vistaMain);
    pilaVistas->setCurrentWidget(scrollDashboard);
    actualizarMonitoreoPendientes();
    refrescarPendientes();
}

void MainWindow::onCentrosCargados(const QVector<CentroInfo>& centros) {
    centrosDisponibles = centros;
    vistaModuloPaciente->setCentros(centros);

    for (const CentroInfo& centro : centros) {
        if (centro.centerId == centerIdActual) {
            actualizarCapacidad(centro.capacity);
            break;
        }
    }
}

void MainWindow::onPendientesCargados(int centerId, const QVector<PacienteTemp>& pacientes) {
    if (centerId != centerIdActual) {
        return;
    }
    consultaPendientesEnCurso = false;

    QSet<QString> clavesActuales;
    QVector<PacienteTemp> nuevos;
    for (const PacienteTemp& paciente : pacientes) {
        const QString clave = claveIdentidadPaciente(paciente);
        clavesActuales.insert(clave);
        if (!primeraCargaPendientes && !clavesPendientesConocidas.contains(clave)) {
            nuevos.append(paciente);
        }
    }
    if (primeraCargaPendientes) {
        primeraCargaPendientes = false;
    } else if (!nuevos.isEmpty()) {
        // Inserción O(log N); el mínimo (mayor prioridad) sale primero.
        for (const PacienteTemp& paciente : nuevos) {
            colaAlertasPaciente.insert(paciente);
        }
    }
    clavesPendientesConocidas = clavesActuales;

    bool cambioLista = !pendientesRecibidos ||
                       pendientesActuales.size() != pacientes.size();
    if (!cambioLista) {
        for (int i = 0; i < pacientes.size(); ++i) {
            if (claveIdentidadPaciente(pendientesActuales.at(i)) !=
                claveIdentidadPaciente(pacientes.at(i))) {
                cambioLista = true;
                break;
            }
        }
    }

    pendientesActuales = pacientes;
    pendientesRecibidos = true;
    if (cambioLista) {
        reconstruirTablaPacientes();
        actualizarKpis();
        actualizarBarraOcupacion();
    }
    if (admitidosRecibidos) {
        operacionDashboardEnCurso = false;
        setDashboardLoading(false);
    }
    if (alertaPacienteActual == nullptr && !colaAlertasPaciente.is_empty()) {
        mostrarSiguienteAlertaPaciente();
    }
}

void MainWindow::onAdmitidosCargados(int centerId, const QVector<PacienteIngresado>& pacientes) {
    if (centerId != centerIdActual) {
        return;
    }

    admitidosActuales = pacientes;
    admitidosRecibidos = true;
    reconstruirTablaPacientes();
    actualizarKpis();
    actualizarBarraOcupacion();
    if (pendientesRecibidos) {
        operacionDashboardEnCurso = false;
        setDashboardLoading(false);
    }
}

void MainWindow::onOperationOk(const QString& message) {
    operacionDashboardEnCurso = false;
    vistaModuloPaciente->setEnviando(false);
    QMessageBox::information(this, "Operación completada", message);
    api->fetchCenters();
    if (centerIdActual > 0) {
        refrescarPendientes();
    } else {
        setDashboardLoading(false);
    }
}

void MainWindow::onDuplicatePatient(const QString& message) {
    operacionDashboardEnCurso = false;
    vistaModuloPaciente->setEnviando(false);
    QMessageBox::warning(this, "Paciente duplicado", message);
    if (centerIdActual > 0) {
        refrescarPendientes();
    } else {
        setDashboardLoading(false);
    }
}

void MainWindow::onRequestFailed(const QString& operation, const QString& message) {
    if (operation == "health") {
        if (centerIdActual <= 0) {
            lblEstadoDashboard->setText("API no disponible.");
        }
        return;
    }

    if (operation == "trends") {
        return;
    }

    if (operation == "pending-silent") {
        consultaPendientesEnCurso = false;
        return;
    }
    if (operation == "pending") {
        consultaPendientesEnCurso = false;
    }

    if (operation == "admitted") {
        admitidosRecibidos = true;
        lblEstadoDashboard->setText("No se pudo cargar la lista de pacientes ingresados.");
        if (pendientesRecibidos) {
            operacionDashboardEnCurso = false;
            setDashboardLoading(false);
        }
        return;
    }

    if (operation == "centers") {
        if (centrosDisponibles.isEmpty()) {
            vistaModuloPaciente->setCentros({});
        }
        QMessageBox::critical(this, "Error de la API", message);
        return;
    }

    if (operation == "create") {
        vistaModuloPaciente->setEnviando(false);
        QMessageBox::critical(this, "Error de la API", message);
        return;
    }

    if (operation == "admit" || operation == "discharge") {
        operacionDashboardEnCurso = false;
        vistaModuloPaciente->setEnviando(false);
        setDashboardLoading(false);
        lblEstadoDashboard->setText(operation == "admit"
                                        ? "No se pudo ingresar al paciente."
                                        : "No se pudo dar de alta al paciente.");
        QMessageBox::critical(this, "Error de la API", message);
        return;
    }

    vistaModuloPaciente->setEnviando(false);
    if (!operacionDashboardEnCurso) {
        return;
    }
    operacionDashboardEnCurso = false;
    setDashboardLoading(false);
    lblEstadoDashboard->setText("No se pudo actualizar la información del centro.");
    QMessageBox::critical(this, "Error de la API", message);
}

void MainWindow::actualizarCapacidad(int capacidad) {
    capacidadDisponibleActual = capacidad;
    badgeCamas->setText(QString("Camas disponibles: %1").arg(capacidad));
    lblKpiCamas->setText(QString::number(capacidad));
    actualizarBarraOcupacion();
}

void MainWindow::refrescarPendientes() {
    if (centerIdActual <= 0) {
        return;
    }
    pendientesRecibidos = false;
    admitidosRecibidos = false;
    operacionDashboardEnCurso = true;
    consultaPendientesEnCurso = true;
    setDashboardLoading(true);
    api->fetchPendingPatients(centerIdActual);
    api->fetchAdmittedPatients(centerIdActual);
}

void MainWindow::actualizarMonitoreoPendientes() {
    const bool appDisponible =
        QGuiApplication::applicationState() != Qt::ApplicationSuspended;
    const bool activo = centerIdActual > 0 && pilaVistas != nullptr &&
                        pilaVistas->currentWidget() == scrollDashboard &&
                        isVisible() && !isMinimized() && appDisponible;
    if (activo) {
        if (temporizadorPendientes != nullptr && !temporizadorPendientes->isActive()) {
            temporizadorPendientes->start();
        }
        return;
    }
    if (temporizadorPendientes != nullptr) {
        temporizadorPendientes->stop();
    }
    colaAlertasPaciente.clear();
    cerrarAlertaPacienteActual();
}

void MainWindow::consultarPendientesPeriodico() {
    if (centerIdActual <= 0 || consultaPendientesEnCurso || operacionDashboardEnCurso) {
        return;
    }
    if (pilaVistas == nullptr || pilaVistas->currentWidget() != scrollDashboard || !isVisible()) {
        return;
    }
    consultaPendientesEnCurso = true;
    api->fetchPendingPatients(centerIdActual, true);
}

void MainWindow::mostrarSiguienteAlertaPaciente() {
    if (alertaPacienteActual != nullptr || colaAlertasPaciente.is_empty()) {
        return;
    }
    if (pilaVistas == nullptr || pilaVistas->currentWidget() != scrollDashboard) {
        colaAlertasPaciente.clear();
        return;
    }
    // Extracción del mínimo O(log N).
    mostrarAlertaPaciente(colaAlertasPaciente.get());
}

void MainWindow::mostrarAlertaPaciente(const PacienteTemp& paciente) {
    auto* toast = new QFrame(this);
    toast->setObjectName("alertaPacienteToast");
    toast->setAttribute(Qt::WA_StyledBackground, true);
    toast->setStyleSheet(QString(
        "#alertaPacienteToast { background-color: %1; border-radius: 12px; }")
        .arg(colorNivelTriaje(paciente.triageLevel)));

    auto* sombra = new QGraphicsDropShadowEffect(toast);
    sombra->setBlurRadius(24);
    sombra->setOffset(0, 8);
    sombra->setColor(QColor(15, 23, 42, 110));
    toast->setGraphicsEffect(sombra);

    auto* layout = new QVBoxLayout(toast);
    layout->setContentsMargins(16, 14, 12, 14);
    layout->setSpacing(8);

    auto* filaSuperior = new QHBoxLayout();
    filaSuperior->setSpacing(12);

    auto* lblIcono = new QLabel(toast);
    lblIcono->setObjectName("alertaToastIcono");
    lblIcono->setAttribute(Qt::WA_StyledBackground, true);
    lblIcono->setFixedSize(44, 44);
    lblIcono->setAlignment(Qt::AlignCenter);
    lblIcono->setPixmap(QPixmap(":/resources/icono_alerta.png")
                            .scaled(26, 26, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    auto* bloqueTitulo = new QVBoxLayout();
    bloqueTitulo->setSpacing(2);
    auto* lblTitulo = new QLabel("Paciente en camino", toast);
    lblTitulo->setObjectName("alertaToastTitulo");
    auto* lblSubtitulo = new QLabel("Ha sido asignado a este centro.", toast);
    lblSubtitulo->setObjectName("alertaToastSubtitulo");
    lblSubtitulo->setWordWrap(true);
    bloqueTitulo->addWidget(lblTitulo);
    bloqueTitulo->addWidget(lblSubtitulo);

    auto* btnCerrar = new QPushButton("×", toast);
    btnCerrar->setObjectName("alertaToastCerrar");
    btnCerrar->setFixedSize(28, 28);
    btnCerrar->setCursor(Qt::PointingHandCursor);
    btnCerrar->setToolTip("Cerrar alerta");
    btnCerrar->setAccessibleName("Cerrar alerta");

    filaSuperior->addWidget(lblIcono, 0, Qt::AlignTop);
    filaSuperior->addLayout(bloqueTitulo, 1);
    filaSuperior->addWidget(btnCerrar, 0, Qt::AlignTop);
    layout->addLayout(filaSuperior);

    auto* lblPaciente = new QLabel(
        nombreVisiblePaciente(paciente.firstName, paciente.lastName), toast);
    lblPaciente->setObjectName("alertaToastPaciente");
    lblPaciente->setWordWrap(true);
    layout->addWidget(lblPaciente);

    QStringList detalles;
    if (paciente.age > 0) {
        detalles << QString("%1 años").arg(paciente.age);
    }
    if (!paciente.cedula.isEmpty()) {
        detalles << QString("Cédula %1").arg(paciente.cedula);
    }
    if (!detalles.isEmpty()) {
        auto* lblDetalle = new QLabel(detalles.join(" · "), toast);
        lblDetalle->setObjectName("alertaToastDetalle");
        lblDetalle->setWordWrap(true);
        layout->addWidget(lblDetalle);
    }

    auto* lblNivel = new QLabel(etiquetaNivelTriaje(paciente.triageLevel), toast);
    lblNivel->setObjectName("alertaToastNivel");
    lblNivel->setAlignment(Qt::AlignCenter);
    layout->addWidget(lblNivel, 0, Qt::AlignLeft);

    const QString sintomas = paciente.symptoms.trimmed();
    if (!sintomas.isEmpty()) {
        auto* lblSintomas = new QLabel(resumirSintomas(sintomas), toast);
        lblSintomas->setObjectName("alertaToastDetalle");
        lblSintomas->setWordWrap(true);
        layout->addWidget(lblSintomas);
    }

    connect(btnCerrar, &QPushButton::clicked, this,
            &MainWindow::cerrarAlertaPacienteActual);

    alertaPacienteActual = toast;
    actualizarPosicionAlertaPaciente();
    toast->show();
    toast->raise();
    if (temporizadorCierreAlerta != nullptr) {
        temporizadorCierreAlerta->start();
    }
}

void MainWindow::cerrarAlertaPacienteActual() {
    if (temporizadorCierreAlerta != nullptr) {
        temporizadorCierreAlerta->stop();
    }
    const bool habiaAlerta = alertaPacienteActual != nullptr;
    if (habiaAlerta) {
        QWidget* anterior = alertaPacienteActual.data();
        alertaPacienteActual.clear();
        anterior->hide();
        anterior->deleteLater();
    }
    if (habiaAlerta && !colaAlertasPaciente.is_empty()) {
        QTimer::singleShot(0, this, &MainWindow::mostrarSiguienteAlertaPaciente);
    }
}

void MainWindow::actualizarPosicionAlertaPaciente() {
    if (alertaPacienteActual == nullptr) {
        return;
    }
    const bool movil = UiResponsive::esModoMovil(this);
    const int margen = movil ? 12 : 20;
    const int anchoDisponible = qMax(240, width() - margen * 2);
    const int ancho = qMin(380, anchoDisponible);
    alertaPacienteActual->setFixedWidth(ancho);
    alertaPacienteActual->adjustSize();
    const int x = qMax(margen, width() - alertaPacienteActual->width() - margen);
    alertaPacienteActual->move(x, margen);
    alertaPacienteActual->raise();
}

void MainWindow::setDashboardLoading(bool cargando) {
    btnActualizarPendientes->setEnabled(!cargando);
    btnActualizarPendientes->setText(cargando ? "Actualizando..." : "Actualizar lista");
    if (tablaPendientes == nullptr) {
        return;
    }
    for (int fila = 0; fila < tablaPendientes->rowCount(); ++fila) {
        if (auto* contenedor = tablaPendientes->cellWidget(fila, columnaAcciones)) {
            contenedor->setEnabled(!cargando);
        }
    }
    if (cargando) {
        lblEstadoDashboard->setText("Cargando pacientes...");
    }
}

void MainWindow::aplicarModoResponsivoTabla(bool movil) {
    if (tablaPendientes == nullptr) {
        return;
    }
    QHeaderView* encabezado = tablaPendientes->horizontalHeader();
    const int columnasOcultasMovil[] = {0, 1, 3, 5, 6, 7};
    for (int columna : columnasOcultasMovil) {
        tablaPendientes->setColumnHidden(columna, movil);
    }
    tablaPendientes->setWordWrap(movil);
    tablaPendientes->horizontalHeader()->setMinimumSectionSize(36);
    if (movil) {
        for (int columna : columnasOcultasMovil) {
            encabezado->setSectionResizeMode(columna, QHeaderView::Fixed);
        }
        tablaPendientes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        encabezado->setSectionResizeMode(2, QHeaderView::Stretch);
        encabezado->setSectionResizeMode(4, QHeaderView::Fixed);
        encabezado->setSectionResizeMode(columnaAcciones, QHeaderView::Fixed);
        tablaPendientes->setColumnWidth(4, 52);
        tablaPendientes->setColumnWidth(columnaAcciones, 160);
    } else {
        tablaPendientes->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        for (int columna : {0, 3, 4, 5, 7}) {
            encabezado->setSectionResizeMode(columna, QHeaderView::ResizeToContents);
        }
        for (int columna : {1, 2, 6}) {
            encabezado->setSectionResizeMode(columna, QHeaderView::Stretch);
        }
        encabezado->setSectionResizeMode(columnaAcciones, QHeaderView::Fixed);
        tablaPendientes->setColumnWidth(columnaAcciones, 196);
    }
    ajustarLayoutAccionesTabla(movil);
}

void MainWindow::ajustarLayoutAccionesTabla(bool movil) {
    if (tablaPendientes == nullptr) {
        return;
    }
    for (int fila = 0; fila < tablaPendientes->rowCount(); ++fila) {
        if (auto* contenedor = tablaPendientes->cellWidget(fila, columnaAcciones)) {
            if (auto* layoutBotones = qobject_cast<QHBoxLayout*>(contenedor->layout())) {
                layoutBotones->setContentsMargins(movil ? 4 : 10, movil ? 4 : 8,
                                                  movil ? 4 : 10, movil ? 4 : 8);
                layoutBotones->setSpacing(movil ? 4 : 8);
            }
        }
    }
}

void MainWindow::reconstruirTablaPacientes() {
    tablaPendientes->setRowCount(0);
    filasPacientes.clear();
    const bool movil = UiResponsive::esModoMovil(this);

    auto agregarFila = [this, movil](int id, const QString& cedula, const QString& nombre, int edad,
                                     int nivel, int puntaje, const QString& sintomas,
                                     bool ingresado) {
        const int fila = tablaPendientes->rowCount();
        tablaPendientes->insertRow(fila);

        const QString celdas[] = {
            QString::number(id),
            cedula.isEmpty() ? QString("Sin cédula") : cedula,
            nombre,
            edad > 0 ? QString::number(edad) : QString("N/D"),
            QString(),
            QString::number(puntaje),
            resumirSintomas(sintomas)
        };
        for (int columna = 0; columna < 7; ++columna) {
            auto* item = new QTableWidgetItem(celdas[columna]);
            if (columna == 0 || columna == 3 || columna == 5) {
                item->setTextAlignment(Qt::AlignCenter);
            }
            if (columna == 6) {
                item->setToolTip(sintomas);
            }
            tablaPendientes->setItem(fila, columna, item);
        }

        auto* badgeNivel = crearBadge(tablaPendientes, nivelRomano(nivel),
                                      QString("badgeNivel%1").arg(qBound(1, nivel, 5)));
        badgeNivel->setMinimumHeight(24);
        tablaPendientes->setCellWidget(fila, 4, badgeNivel);

        auto* badgeEstado = crearBadge(tablaPendientes,
                                       ingresado ? "Ingresado" : "En espera",
                                       ingresado ? "badgeIngresado" : "badgeEspera");
        badgeEstado->setMinimumHeight(24);
        tablaPendientes->setCellWidget(fila, 7, badgeEstado);

        auto* contenedor = new QWidget(tablaPendientes);
        auto* botonesFila = new QHBoxLayout(contenedor);
        botonesFila->setContentsMargins(movil ? 4 : 10, movil ? 4 : 8,
                                        movil ? 4 : 10, movil ? 4 : 8);
        botonesFila->setSpacing(movil ? 4 : 8);
        botonesFila->setAlignment(Qt::AlignCenter);

        auto* boton = new QPushButton(ingresado ? "Dar de alta" : "Ingresar", contenedor);
        boton->setObjectName(ingresado ? "btnDarAlta" : "btnIngresar");
        if (!ingresado) {
            boton->setProperty("primario", true);
        }
        boton->setCursor(Qt::PointingHandCursor);
        boton->setMinimumHeight(44);
        if (ingresado) {
            connect(boton, &QPushButton::clicked, this, [this, fila]() { darAltaFila(fila); });
        } else {
            connect(boton, &QPushButton::clicked, this, [this, fila]() { ingresarFila(fila); });
        }
        botonesFila->addWidget(boton);

#ifdef HAVE_QR_FEATURES
        if (!ingresado) {
            auto* btnVerQr = new QPushButton(contenedor);
            btnVerQr->setIcon(crearIconoDoble(":/resources/eye.png", ":/resources/scan_icon.png"));
            btnVerQr->setIconSize(QSize(40, 18));
            btnVerQr->setToolTip("Ver código QR");
            btnVerQr->setAccessibleName("Ver QR");
            btnVerQr->setFixedSize(44, 44);
            btnVerQr->setStyleSheet("background-color: #0ea5e9; border: none; border-radius: 4px; padding: 0px;");
            btnVerQr->setCursor(Qt::PointingHandCursor);
            connect(btnVerQr, &QPushButton::clicked, this, [this, fila]() { mostrarQrPaciente(fila); });
            botonesFila->addWidget(btnVerQr);
        }
#endif

        tablaPendientes->setCellWidget(fila, columnaAcciones, contenedor);

        filasPacientes.append({ingresado, id});
    };

    // MinHeap de DeSiGNAR: inserción/extracción O(log N) por paciente.
    Designar::DynHeap<PacienteTemp, ComparadorPacientePendiente> pacientesEnEspera;
    for (const PacienteTemp& paciente : pendientesActuales) {
        pacientesEnEspera.insert(paciente);
    }
    while (!pacientesEnEspera.is_empty()) {
        const PacienteTemp paciente = pacientesEnEspera.get();
        agregarFila(paciente.id, paciente.cedula,
                    nombreVisiblePaciente(paciente.firstName, paciente.lastName),
                    paciente.age, paciente.triageLevel, paciente.triageScore, paciente.symptoms,
                    false);
    }
    for (const PacienteIngresado& paciente : admitidosActuales) {
        agregarFila(paciente.patientId, paciente.cedula,
                    nombreVisiblePaciente(paciente.firstName, paciente.lastName),
                    paciente.age, paciente.triageLevel, paciente.triageScore, paciente.symptoms,
                    true);
    }

    ajustarLayoutAccionesTabla(movil);
    aplicarFiltroTabla();
}

void MainWindow::aplicarFiltroTabla() {
    const int filtro = grupoFiltro != nullptr ? grupoFiltro->checkedId() : 0;
    for (int fila = 0; fila < filasPacientes.size(); ++fila) {
        const bool ingresado = filasPacientes.at(fila).ingresado;
        const bool visible = filtro == 0 ||
                             (filtro == 1 && !ingresado) ||
                             (filtro == 2 && ingresado);
        tablaPendientes->setRowHidden(fila, !visible);
    }
    lblEstadoDashboard->setText(
        QString("%1 en espera · %2 ingresado(s)")
            .arg(pendientesActuales.size())
            .arg(admitidosActuales.size()));
}

void MainWindow::actualizarKpis() {
    lblKpiPendientes->setText(QString::number(pendientesActuales.size()));
    lblKpiIngresados->setText(QString::number(admitidosActuales.size()));
    lblKpiCamas->setText(QString::number(capacidadDisponibleActual));

    int conteos[5] = {0, 0, 0, 0, 0};
    for (const PacienteTemp& paciente : pendientesActuales) {
        if (paciente.triageLevel >= 1 && paciente.triageLevel <= 5) {
            ++conteos[paciente.triageLevel - 1];
        }
    }
    for (const PacienteIngresado& paciente : admitidosActuales) {
        if (paciente.triageLevel >= 1 && paciente.triageLevel <= 5) {
            ++conteos[paciente.triageLevel - 1];
        }
    }

    int nivelPredominante = -1;
    for (int i = 0; i < 5; ++i) {
        if (conteos[i] > 0 && (nivelPredominante < 0 || conteos[i] > conteos[nivelPredominante])) {
            nivelPredominante = i;
        }
    }
    lblKpiUrgencia->setText(nivelPredominante < 0 ? "-" : nivelRomano(nivelPredominante + 1));
}

void MainWindow::actualizarBarraOcupacion() {
    const int ocupado = admitidosActuales.size();
    const int enCamino = pendientesActuales.size();
    const int capacidadTotal = capacidadDisponibleActual + ocupado;
    barraOcupacion->setDatos(ocupado, enCamino, capacidadTotal);
}

void MainWindow::mostrarDialogoKpis() {
    QDialog dialog(this);
    dialog.setWindowTitle("Panel de KPIs");
    dialog.setSizeGripEnabled(true);

    const bool movil = UiResponsive::esModoMovil(this);
    UiResponsive::ajustarDialogo(&dialog, QSize(920, 640), this);

    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(movil ? 8 : 12, movil ? 8 : 12,
                               movil ? 8 : 12, movil ? 8 : 12);
    layout->setSpacing(movil ? 8 : 12);

    auto* pestañas = new QTabWidget(&dialog);
    pestañas->setElideMode(Qt::ElideRight);
    pestañas->setUsesScrollButtons(true);
    pestañas->setMinimumWidth(0);

    auto agregarPestana = [pestañas, movil](QWidget* contenido,
                                                  const QString& titulo) {
        contenido->setMinimumWidth(0);
        auto* scroll = new QScrollArea(pestañas);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setMinimumWidth(0);
        UiResponsive::configurarScroll(scroll, movil);
        scroll->setWidget(contenido);
        pestañas->addTab(scroll, titulo);
    };

    auto* resumen = new QWidget(&dialog);
    auto* layoutResumen = new QVBoxLayout(resumen);
    auto* textoResumen = new QLabel(
        QString("Centro: %1\n\nPacientes en espera: %2\nPacientes ingresados: %3\n"
                "Camas disponibles: %4\nNivel urgente predominante: %5")
            .arg(lblTituloDashboard->text())
            .arg(pendientesActuales.size())
            .arg(admitidosActuales.size())
             .arg(capacidadDisponibleActual)
             .arg(lblKpiUrgencia->text()), resumen);
    textoResumen->setWordWrap(true);
    layoutResumen->addWidget(textoResumen);
    agregarPestana(resumen, "Resumen");

    auto* panelCriticos = new PanelKpi3Widget(&dialog);
    panelCriticos->setPendientes(pendientesActuales);
    agregarPestana(panelCriticos, "Nivel I/II en espera");

    auto* panelTendencias = new PanelKpi7Widget(centerIdActual, &dialog);
    connect(panelTendencias, &PanelKpi7Widget::solicitarTendencias, &dialog,
            [this](int days) { api->fetchTrends(centerIdActual, days); });
    connect(api, &ApiClient::trendsLoaded, &dialog,
            [panelTendencias](int centerId, const QVector<DatoTendencia>& tendencias) {
                if (centerId == panelTendencias->centerId()) {
                    panelTendencias->setTendencias(tendencias);
                }
            });
    agregarPestana(panelTendencias, "Tendencias (histórico)");
    api->fetchTrends(centerIdActual, 7);

    // Las tablas internas también reciben gesto táctil en móvil.
    for (auto* area : dialog.findChildren<QAbstractScrollArea*>()) {
        if (qobject_cast<QScrollArea*>(area) == nullptr) {
            UiResponsive::configurarScroll(area, movil);
        }
    }

    layout->addWidget(pestañas, 1);

    auto* botonCerrar = new QPushButton("Cerrar", &dialog);
    connect(botonCerrar, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(botonCerrar, 0, Qt::AlignRight);

    dialog.exec();
}

void MainWindow::ingresarFila(int fila) {
    if (fila < 0 || fila >= filasPacientes.size() || filasPacientes.at(fila).ingresado) {
        return;
    }

    const FilaPaciente& seleccion = filasPacientes.at(fila);
    PacienteTemp paciente;
    bool encontrado = false;
    for (const PacienteTemp& pendiente : pendientesActuales) {
        if (pendiente.id == seleccion.id) {
            paciente = pendiente;
            encontrado = true;
            break;
        }
    }

    QString cedula = encontrado ? paciente.cedula : QString();
    if (cedula == "Sin cédula") {
        cedula.clear();
    }
    QString nombre = encontrado ? paciente.firstName : QString();
    QString apellido = encontrado ? paciente.lastName : QString();

    if (!encontrado) {
        if (auto* item = tablaPendientes->item(fila, 1)) {
            cedula = item->text();
        }
        if (cedula == "Sin cédula") {
            cedula.clear();
        }
        if (auto* item = tablaPendientes->item(fila, 2)) {
            const QString texto = item->text();
            if (texto != QStringLiteral("Paciente sin nombre")) {
                const QStringList partes = texto.split(' ', Qt::SkipEmptyParts);
                if (!partes.isEmpty()) {
                    nombre = partes.first();
                    apellido = partes.mid(1).join(' ');
                }
            }
        }
    }

    DialogoIngresoPaciente dialogo(cedula, nombre, apellido, this);
    if (dialogo.exec() != QDialog::Accepted) {
        return;
    }

    operacionDashboardEnCurso = true;
    setDashboardLoading(true);
    api->admitPatient(centerIdActual, seleccion.id, dialogo.cedula(),
                      dialogo.nombre(), dialogo.apellido());
}

void MainWindow::darAltaFila(int fila) {
    if (fila < 0 || fila >= filasPacientes.size() || !filasPacientes.at(fila).ingresado) {
        return;
    }

    const int patientId = filasPacientes.at(fila).id;
    QString nombre;
    if (auto* item = tablaPendientes->item(fila, 2)) {
        nombre = item->text();
    }
    if (nombre.isEmpty()) {
        nombre = "Paciente sin nombre";
    }

    QString cedula;
    for (const PacienteIngresado& paciente : admitidosActuales) {
        if (paciente.patientId == patientId) {
            cedula = paciente.cedula.trimmed();
            break;
        }
    }
    if (cedula.isEmpty()) {
        if (auto* item = tablaPendientes->item(fila, 1)) {
            cedula = item->text().trimmed();
        }
        if (cedula == "Sin cédula") {
            cedula.clear();
        }
    }
    if (cedula.isEmpty()) {
        QMessageBox::warning(this, "Dar de alta",
                             "No se pudo obtener la cédula del paciente para dar de alta.");
        return;
    }

    const auto respuesta = QMessageBox::question(
        this, "Dar de alta",
        QString("¿Dar de alta a %1 (Cédula %2)?").arg(nombre, cedula),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (respuesta != QMessageBox::Yes) {
        return;
    }

    operacionDashboardEnCurso = true;
    setDashboardLoading(true);
    api->dischargePatient(centerIdActual, cedula);
}

void MainWindow::enviarPaciente(const QJsonObject& datos) {
    api->createTempPatient(datos);
}

#ifdef HAVE_QR_FEATURES
void MainWindow::abrirDialogoQr()
{
    DialogoIngresoQr dlg(this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    QString cedula = dlg.cedula();
    int tempId = -1;
    const QString nombreQr = dlg.nombre();
    const QString apellidoQr = dlg.apellido();

    // El QR no incluye cédula; se localiza al paciente por nombre y apellido.
    // Un paciente desconocido sin nombre no se puede identificar de forma única
    // por este medio; debe ingresarse desde la fila del dashboard.
    if (!esNombreQrNoInformado(nombreQr) || !esNombreQrNoInformado(apellidoQr)) {
        for (const auto& p : pendientesActuales) {
            if (p.firstName == nombreQr && p.lastName == apellidoQr) {
                tempId = p.id;
                break;
            }
        }
    }

    if (tempId == -1) {
        QMessageBox::warning(this, "No encontrado",
                             "El paciente no se encuentra en la cola de espera.");
        return;
    }

    operacionDashboardEnCurso = true;
    setDashboardLoading(true);
    api->admitPatient(centerIdActual, tempId, cedula, dlg.nombre(), dlg.apellido());
}

void MainWindow::mostrarQrPaciente(int fila)
{
    if (fila < 0 || fila >= filasPacientes.size()) {
        return;
    }

    const FilaPaciente& seleccion = filasPacientes.at(fila);
    const PacienteTemp* encontrado = nullptr;
    for (const PacienteTemp& pendiente : pendientesActuales) {
        if (pendiente.id == seleccion.id) {
            encontrado = &pendiente;
            break;
        }
    }
    if (!encontrado) {
        return;
    }
    const PacienteTemp& p = *encontrado;

    QDialog dlg(this);
    dlg.setWindowTitle("Código QR del Paciente");
    dlg.setMinimumSize(0, 0);
    dlg.setSizeGripEnabled(true);

    const bool movil = UiResponsive::esModoMovil(this);
    auto* layout = new QVBoxLayout(&dlg);
    layout->setContentsMargins(movil ? 10 : 14, movil ? 10 : 14,
                               movil ? 10 : 14, movil ? 10 : 14);
    layout->setSpacing(10);

    auto* scroll = new QScrollArea(&dlg);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    UiResponsive::configurarScroll(scroll, movil);

    auto* contenido = new QWidget();
    auto* layoutContenido = new QVBoxLayout(contenido);
    layoutContenido->setContentsMargins(0, 0, 0, 0);
    layoutContenido->setSpacing(10);

    auto* titulo = new QLabel(
        QString("Paciente: %1").arg(nombreVisiblePaciente(p.firstName, p.lastName)), contenido);
    titulo->setStyleSheet("font-weight: bold; font-size: 14px;");
    titulo->setAlignment(Qt::AlignCenter);
    titulo->setWordWrap(true);

    auto* qrWidget = new QrPacienteWidget(contenido);
    qrWidget->setDatosPaciente(
        p.firstName,
        p.lastName,
        p.age,
        "Ninguno",
        "General",
        p.symptoms,
        p.triageLevel
    );

    layoutContenido->addWidget(titulo);
    layoutContenido->addWidget(qrWidget, 1, Qt::AlignCenter);
    scroll->setWidget(contenido);
    layout->addWidget(scroll, 1);

    auto* btnCerrar = new QPushButton("Cerrar", &dlg);
    btnCerrar->setMinimumHeight(44);
    btnCerrar->setStyleSheet("background-color: #18B5A7; color: white; font-weight: bold; padding: 8px; border-radius: 6px;");
    connect(btnCerrar, &QPushButton::clicked, &dlg, &QDialog::accept);
    layout->addWidget(btnCerrar);

    UiResponsive::ajustarDialogo(&dlg, QSize(440, 620), this);
    dlg.exec();
}

#endif
