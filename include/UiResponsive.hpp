#pragma once

#include <QAbstractScrollArea>
#include <QDialog>
#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <QScroller>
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

// Deja cualquier área desplazable lista para gestos táctiles. En móvil se
// ocultan ambas barras y el desplazamiento queda a cargo de QScroller; en
// escritorio se conserva la barra vertical como respaldo.
inline void configurarScroll(QAbstractScrollArea* area, bool movil) {
    if (area == nullptr) {
        return;
    }
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setVerticalScrollBarPolicy(movil ? Qt::ScrollBarAlwaysOff
                                           : Qt::ScrollBarAsNeeded);
    if (QWidget* viewport = area->viewport()) {
        viewport->setAttribute(Qt::WA_AcceptTouchEvents, true);
        if (QScroller::scroller(viewport) == nullptr) {
            QScroller::grabGesture(viewport, QScroller::TouchGesture);
        }
    }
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
