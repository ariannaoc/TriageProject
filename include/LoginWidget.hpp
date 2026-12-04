#pragma once
#include <QWidget>
#include <QString>
#include <QResizeEvent>
#include "ModelosCentro.hpp"
#include "ModelosApi.hpp"
#include <QComboBox>

class ApiClient;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QSpinBox;
class QPushButton;
class QTabWidget;

class LoginWidget : public QWidget {
    Q_OBJECT

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    ApiClient* api;
    AVLTree<CredencialCentro>* repositorioCentros;
    bool esperandoLogin;

    QLineEdit* inputLoginUser;
    QLineEdit* inputLoginPass;
    QPushButton* btnEntrar;
    QLabel* lblEstadoLogin;

    QLineEdit* inputRegNombreCentro;
    QButtonGroup* grupoTipoCentro = nullptr;
    QSpinBox* spinRegCapacidad;
    QLineEdit* inputRegUser;
    QLineEdit* inputRegPass;
    QComboBox* comboRegTipoCentro;
    QLabel* lblFondo = nullptr;
    QTabWidget* pestanasAuth;

    void configurarUI();
    void setLoginLoading(bool cargando);

private slots:
    void procesarLogin();
    void procesarRegistro();
    void onLoginOk(const SesionCentro& sesion);
    void onRequestFailed(const QString& operation, const QString& message);
    void onRequestFinished();

public:
    explicit LoginWidget(ApiClient* api, AVLTree<CredencialCentro>* repo, QWidget* parent = nullptr);

signals:
    void loginExitoso(const SesionCentro& centroAutenticado);
    void volverAlMain();
};
