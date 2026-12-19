#pragma once

#include <QAbstractScrollArea>
#include <QDialog>
#include <QGuiApplication>
#include <QLabel>
#include <QPixmap>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QWidget>

namespace UiResponsive {

inline int anchoPantalla(const QWidget* widget) {
    QScreen* pantalla = widget != nullptr ? widget->screen() : nullptr;
    if (pantalla == nullptr) {
        pantalla = QGuiApplication::primaryScreen();
    }
    return pantalla != nullptr ? pantalla->availableGeometry().width() : 1024;
}

inline bool esModoMovil(const QWidget* widget, int umbral = 768) {
#ifdef Q_OS_ANDROID
    Q_UNUSED(widget);
    Q_UNUSED(umbral);
    return true;
#endif
    if (widget == nullptr) {
        return anchoPantalla(nullptr) < umbral;
    }
    // Un diálogo es una ventana propia; para decidir usamos la ventana padre
    // (MainWindow) o, si no hay, la pantalla. Así un diálogo estrecho en
    // escritorio no se trata como móvil.
    const QWidget* referencia = widget;
    if (widget->isWindow()) {
        if (const QWidget* padre = widget->parentWidget()) {
            referencia = padre;
        }
    }
    const QWidget* ventana = referencia->window() != nullptr ? referencia->window()
                                                             : referencia;
    return ventana->width() < umbral || anchoPantalla(widget) < umbral;
}

inline QRect areaDisponible(const QWidget* widget) {
    QScreen* pantalla = widget != nullptr ? widget->screen() : nullptr;
    if (pantalla == nullptr) {
        pantalla = QGuiApplication::primaryScreen();
    }
    return pantalla != nullptr ? pantalla->availableGeometry() : QRect(0, 0, 1024, 768);
}

// Restaura el comportamiento de la versión con barra lateral visible: el
// desplazamiento se hace con la barra vertical del área, sin capturar eventos
// táctiles ni registrar gestos de QScroller.
inline void configurarScroll(QAbstractScrollArea* area, bool movil) {
    Q_UNUSED(movil);
    if (area == nullptr) {
        return;
    }
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    if (area->verticalScrollBarPolicy() != Qt::ScrollBarAsNeeded) {
        area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    }
}

inline void configurarFondoEscalado(QLabel* label, const QString& ruta) {
    if (label == nullptr) {
        return;
    }
    label->setScaledContents(false);
    label->setProperty("fondoRuta", ruta);
    label->setProperty("fondoOriginal", QPixmap(ruta));
    label->setProperty("fondoEscaladoTamano", QSize());
}

inline void actualizarFondoEscalado(QLabel* label) {
    if (label == nullptr) {
        return;
    }
    const QPixmap original = label->property("fondoOriginal").value<QPixmap>();
    const QSize tamano = label->size();
    if (original.isNull() || tamano.isEmpty() ||
        label->property("fondoEscaladoTamano").toSize() == tamano) {
        return;
    }
    label->setPixmap(original.scaled(tamano, Qt::IgnoreAspectRatio,
                                     Qt::SmoothTransformation));
    label->setProperty("fondoEscaladoTamano", tamano);
}

// Ajusta un diálogo al espacio real (pantalla + ventana padre) sin permitir que
// el tamaño preferido lo desborde en pantallas pequeñas.
inline void ajustarDialogo(QDialog* dialogo, const QSize& preferido, QWidget* padre) {
    if (dialogo == nullptr) {
        return;
    }
    const QRect pantalla = areaDisponible(padre != nullptr ? padre : dialogo);
    int anchoMax = qMax(280, pantalla.width() - 24);
    int altoMax = qMax(280, pantalla.height() - 24);
    if (padre != nullptr && padre->window() != nullptr) {
        anchoMax = qMin(anchoMax, qMax(280, padre->window()->width() - 24));
        altoMax = qMin(altoMax, qMax(280, padre->window()->height() - 24));
    }
    dialogo->resize(qBound(240, preferido.width(), anchoMax),
                    qBound(240, preferido.height(), altoMax));
}

}  // namespace UiResponsive
