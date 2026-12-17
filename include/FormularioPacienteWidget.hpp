#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QResizeEvent>
#include <QSpinBox>
#include <QTimer>
#include <QWidget>
#include <QGraphicsOpacityEffect>
#include <QPixmap>
#include <QResizeEvent>

#ifdef HAVE_QT_POSITIONING
#include <QGeoPositionInfo>
#include <QGeoPositionInfoSource>
#endif

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "ApiClient.hpp"
#include "BosqueTriaje.hpp"
#include "GestorCentros.hpp"
#include "MapaSelectorWidget.hpp"
#include "ModelosApi.hpp"
#include "MotorEnrutamiento.hpp"
#include "MotorTriaje.hpp"

class QButtonGroup;
class QFormLayout;
class QHBoxLayout;
class QVBoxLayout;
class FlowLayout;

class FormularioPacienteWidget : public QWidget {
    Q_OBJECT

public:
    explicit FormularioPacienteWidget(QWidget* parent = nullptr);

    void setApiClient(ApiClient* api);
    void setCentros(const QVector<CentroInfo>& centros);
    void setEnviando(bool enviando);

signals:
    void volverAlMain();
    void pacienteListo(const QJsonObject& datos);

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void verificarEmbarazo();
    void onCategoriaCambiada(int indice);
    void detectarUbicacion();
#ifdef HAVE_QT_POSITIONING
    void onPosicionActualizada(const QGeoPositionInfo& info);
#endif
    void onUbicacionSeleccionada(double latitud, double longitud);
    void enviarFormulario();

private:
    void cargarCatalogos();
    void configurarUI();
    void configurarGps();
    void aplicarEstilos();
    void reconstruirSintomas();
    void ajustarEtiquetasChips();
    void fallbackUbicacionPorIp();
    QPushButton* crearChip(const QString& texto, QWidget* parent,
                           QButtonGroup* grupo = nullptr, int id = -1);
    std::vector<CentroSalud> centrosLocales() const;
    char sexoSeleccionado() const;
    bool calcularTriajeYCentro(ResultadoTriaje& triaje, ResultadoEnrutamiento& ruta) const;
    bool allowAmbulancia(NivelTriaje nivel) const;

    QVBoxLayout* layoutContenido = nullptr;
    QHBoxLayout* layoutBotones = nullptr;
    QButtonGroup* grupoAfectado = nullptr;
    QButtonGroup* grupoSexo = nullptr;
    QButtonGroup* grupoCategoria = nullptr;

    QSpinBox* spinEdad;
    QLineEdit* txtNombre;
    QLineEdit* txtApellido;
    QLineEdit* txtUbicacion;
    QPushButton* btnUbicacion;
    QLabel* lblUbicacionEstado;
    QLabel* lblCoordenadas;
    MapaSelectorWidget* mapaSelector;

    QWidget* widgetCategorias = nullptr;
    QWidget* widgetPanelSintomas = nullptr;
    QWidget* widgetSintomas = nullptr;
    FlowLayout* layoutCategorias = nullptr;
    FlowLayout* layoutSintomas = nullptr;
    QLabel* lblCategoriaSeleccionada = nullptr;
    QPushButton* btnCambiarCategoria = nullptr;
    QLabel* lblGuiaSintomas = nullptr;

    QLabel* lblEstadoFormulario = nullptr;

    QPushButton* btnEvaluar = nullptr;
    QPushButton* btnVolver = nullptr;

    ApiClient* api = nullptr;
    QNetworkAccessManager redUbicacion;

#ifdef HAVE_QT_POSITIONING
    QGeoPositionInfoSource* fuenteGps = nullptr;
    QTimer* temporizadorGps = nullptr;
#endif
    bool esperandoGps = false;

    std::vector<CategoriaTriaje> catalogoCategorias;
    std::vector<FactorRiesgo> factoresTriaje;
    QJsonArray triageNiveles;
    std::map<QString, QPushButton*> checkFactores;
    std::map<int, QPushButton*> checkSintomas;
    std::vector<OpcionSintoma> opcionesCategoriaActual;
    int categoriaActual = -1;

    BosqueTriaje bosqueTriaje_;
    std::unique_ptr<MotorTriaje> motorTriaje_;
    GestorCentros gestorCentros_;
    MotorEnrutamiento motorEnrutamiento_;

    double latPaciente = 8.5897;
    double lngPaciente = -71.1561;
    bool enviando = false;
    QString ultimoEstado;
    bool disenoMovilInicializado = false;
    bool disenoMovilActual = false;
    int anchoChipsAplicado = -1;
};
