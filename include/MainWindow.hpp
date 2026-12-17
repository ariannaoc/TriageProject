#pragma once
#include <QMainWindow>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QLabel>
#include <QPointer>
#include <QSet>
#include <QVector>
#include <QJsonObject>
#include "ModelosCentro.hpp"
#include <heap.hpp>
#include "ModelosApi.hpp"
#include "LoginWidget.hpp"
#include "FormularioPacienteWidget.hpp"

class ApiClient;
#ifdef HAVE_QR_FEATURES
class DialogoIngresoQr;
#endif
class QButtonGroup;
class QHBoxLayout;
class QTableWidget;
class QPushButton;
class QScrollArea;
class QTimer;
class QVBoxLayout;
class BarraOcupacionWidget;

struct ComparadorPacientePendiente {
    bool operator()(const PacienteTemp& a, const PacienteTemp& b) const {
        if (a.triageLevel != b.triageLevel) {
            return a.triageLevel < b.triageLevel;
        }
        if (a.triageScore != b.triageScore) {
            return a.triageScore > b.triageScore;
        }
        return a.id < b.id;
    }
};

class MainWindow : public QMainWindow {
    Q_OBJECT

    struct FilaPaciente {
        bool ingresado = false;
        int id = 0;
    };

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    ApiClient* api;
    QStackedWidget* pilaVistas;
    QVector<QWidget*> historialNavegacion;

    // Vistas del sistema
    QWidget* vistaMain;
    FormularioPacienteWidget* vistaModuloPaciente;
    LoginWidget* vistaLoginCentro;
    QWidget* vistaDashboardCentro;
    QScrollArea* scrollLogin = nullptr;
    QScrollArea* scrollDashboard;
    QVBoxLayout* layoutDashboard = nullptr;
    QHBoxLayout* layCabecera = nullptr;
    QHBoxLayout* cabeceraTabla = nullptr;

    // Cabecera del dashboard
    QLabel* lblTituloDashboard;
    QLabel* lblDetalleCentroDashboard;
    QLabel* lblEstadoDashboard;
    QLabel* badgeCategoria;
    QLabel* badgeNivelMax;
    QLabel* badgeCamas;
    BarraOcupacionWidget* barraOcupacion;
    QPushButton* btnActualizarPendientes;
    QPushButton* btnVerTodosKpis;
#ifdef HAVE_QR_FEATURES
    QPushButton* btnEscanearQr = nullptr;
#endif

    // Tarjetas de resumen
    QLabel* lblKpiPendientes;
    QLabel* lblKpiIngresados;
    QLabel* lblKpiCamas;
    QLabel* lblKpiUrgencia;

    // Gestión de pacientes
    QTableWidget* tablaPendientes = nullptr;
    QButtonGroup* grupoFiltro = nullptr;
    static constexpr int columnaAcciones = 8;
    QVector<FilaPaciente> filasPacientes;
    QVector<PacienteTemp> pendientesActuales;
    QVector<PacienteIngresado> admitidosActuales;
    int capacidadDisponibleActual = 0;
    bool pendientesRecibidos = false;
    bool admitidosRecibidos = false;
    bool modoMovilInicializado = false;
    bool ultimoModoMovil = false;

    // Alertas en tiempo real de pacientes asignados al centro
    QTimer* temporizadorPendientes = nullptr;
    QTimer* temporizadorCierreAlerta = nullptr;
    bool primeraCargaPendientes = true;
    bool consultaPendientesEnCurso = false;
    QSet<QString> clavesPendientesConocidas;
    Designar::DynHeap<PacienteTemp, ComparadorPacientePendiente> colaAlertasPaciente;
    QPointer<QWidget> alertaPacienteActual;

    // Árbol AVL de DeSiGNAR con las credenciales de los centros de salud de Mérida
    AVLTree<CredencialCentro> arbolCentros;
    QVector<CentroInfo> centrosDisponibles;
    SesionCentro sesionActual;
    int centerIdActual;
    bool operacionDashboardEnCurso;

    void precargarCentrosMerida();
    void configurarVistaMain();
    void configurarVistaPacientePlaceholder();
    void configurarVistaDashboardPlaceholder();
    void configurarScrollTactil(QScrollArea* area);
    void navegarA(QWidget* destino);
    void volverAInicio();
    void volverAtras();
    void refrescarPendientes();
    void actualizarMonitoreoPendientes();
    void consultarPendientesPeriodico();
    void mostrarSiguienteAlertaPaciente();
    void mostrarAlertaPaciente(const PacienteTemp& paciente);
    void cerrarAlertaPacienteActual();
    void actualizarPosicionAlertaPaciente();
    void setDashboardLoading(bool cargando);
    void actualizarCapacidad(int capacidad);
    void aplicarModoResponsivoTabla(bool movil);
    void ajustarLayoutAccionesTabla(bool movil);
    void reconstruirTablaPacientes();
    void aplicarFiltroTabla();
    void actualizarKpis();
    void actualizarBarraOcupacion();
    void mostrarDialogoKpis();
    void ingresarFila(int fila);
    void darAltaFila(int fila);

private slots:
#ifdef HAVE_QR_FEATURES
    void mostrarQrPaciente(int fila);
    void abrirDialogoQr();
#endif
    void onLoginOk(const SesionCentro& sesion);
    void onCentrosCargados(const QVector<CentroInfo>& centros);
    void onPendientesCargados(int centerId, const QVector<PacienteTemp>& pacientes);
    void onAdmitidosCargados(int centerId, const QVector<PacienteIngresado>& pacientes);
    void onOperationOk(const QString& message);
    void onDuplicatePatient(const QString& message);
    void onRequestFailed(const QString& operation, const QString& message);
    void enviarPaciente(const QJsonObject& datos);

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;
};
