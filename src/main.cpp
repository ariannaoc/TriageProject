#include <QApplication>
#include <QLoggingCategory>
#include <QFile>
#include <QTimer>
#include "MainWindow.hpp"

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>

namespace {

// Modo inmersivo "sticky": oculta la barra de navegación y la barra de estado
// del sistema Android para dejar solo el contenido de la aplicación.
void ocultarBarrasDelSistema() {
    const QJniObject actividad = QNativeInterface::QAndroidApplication::context();
    if (!actividad.isValid()) {
        return;
    }
    const QJniObject ventana =
        actividad.callObjectMethod("getWindow", "()Landroid/view/Window;");
    if (!ventana.isValid()) {
        return;
    }
    const QJniObject decor =
        ventana.callObjectMethod("getDecorView", "()Landroid/view/View;");
    if (!decor.isValid()) {
        return;
    }

    constexpr jint kLayoutStable = 0x00000100;
    constexpr jint kLayoutHideNavigation = 0x00000200;
    constexpr jint kLayoutFullscreen = 0x00000400;
    constexpr jint kHideNavigation = 0x00000002;
    constexpr jint kFullscreen = 0x00000004;
    constexpr jint kImmersiveSticky = 0x00001000;

    decor.callMethod<void>("setSystemUiVisibility", "(I)V",
                           kLayoutStable | kLayoutHideNavigation | kLayoutFullscreen |
                               kHideNavigation | kFullscreen | kImmersiveSticky);
}

}  // namespace
#endif

int main(int argc, char *argv[]) {
    QLoggingCategory::setFilterRules("qt.multimedia.video.frameconverter=false");
    QLoggingCategory::setFilterRules("qt.gui.imageio.jpeg=false");
    
    QApplication app(argc, argv);

    QFile tema(":/resources/styles/tema_claro.qss");
    if (tema.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(tema.readAll()));
    }

    MainWindow ventana;
    ventana.show();

#ifdef Q_OS_ANDROID
    QTimer::singleShot(0, &ventana, &ocultarBarrasDelSistema);
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &ventana,
                     [](Qt::ApplicationState estado) {
                         if (estado == Qt::ApplicationActive) {
                             ocultarBarrasDelSistema();
                         }
                     });
#endif

    return app.exec();
}