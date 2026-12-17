#include "FlowLayout.hpp"

#include <QWidget>

#include <algorithm>

FlowLayout::FlowLayout(QWidget* parent, int margin, int spacing) : QLayout(parent) {
    setContentsMargins(margin, margin, margin, margin);
    if (spacing >= 0) {
        setSpacing(spacing);
    }
}

FlowLayout::~FlowLayout() {
    while (QLayoutItem* item = takeAt(0)) {
        delete item;
    }
}

void FlowLayout::addItem(QLayoutItem* item) {
    elementos.append(item);
}

int FlowLayout::count() const {
    return elementos.size();
}

QLayoutItem* FlowLayout::itemAt(int index) const {
    return elementos.value(index, nullptr);
}

QLayoutItem* FlowLayout::takeAt(int index) {
    return index >= 0 && index < elementos.size() ? elementos.takeAt(index) : nullptr;
}

Qt::Orientations FlowLayout::expandingDirections() const {
    return Qt::Horizontal;
}

bool FlowLayout::hasHeightForWidth() const {
    return true;
}

int FlowLayout::heightForWidth(int width) const {
    return disponer(QRect(0, 0, width, 0), true);
}

void FlowLayout::setGeometry(const QRect& geometry) {
    QLayout::setGeometry(geometry);
    disponer(geometry, false);
}

QSize FlowLayout::sizeHint() const {
    return minimumSize();
}

QSize FlowLayout::minimumSize() const {
    int altoMaximo = 0;
    for (QLayoutItem* item : elementos) {
        altoMaximo = std::max(altoMaximo, item->minimumSize().height());
    }
    int izquierdo = 0;
    int superior = 0;
    int derecho = 0;
    int inferior = 0;
    getContentsMargins(&izquierdo, &superior, &derecho, &inferior);
    return QSize(izquierdo + derecho, altoMaximo + superior + inferior);
}

int FlowLayout::disponer(const QRect& geometry, bool soloMedir) const {
    int izquierdo = 0;
    int superior = 0;
    int derecho = 0;
    int inferior = 0;
    getContentsMargins(&izquierdo, &superior, &derecho, &inferior);

    const int xInicial = geometry.x() + izquierdo;
    const int xFinal = geometry.right() - derecho;
    const int separacion = spacing();
    const int anchoUtil = std::max(0, xFinal - xInicial);

    int x = xInicial;
    int y = geometry.y() + superior;
    int altoLinea = 0;

    for (QLayoutItem* item : elementos) {
        const QSize preferido = item->sizeHint();
        const int ancho = std::max(preferido.width(), item->minimumSize().width());
        const int alto = std::max(preferido.height(), item->minimumSize().height());

        if (x > xInicial && x + ancho > xFinal && altoLinea > 0) {
            x = xInicial;
            y += altoLinea + separacion;
            altoLinea = 0;
        }

        const QRect destino(x, y, std::min(ancho, anchoUtil), alto);
        if (!soloMedir) {
            item->setGeometry(destino);
        }
        altoLinea = std::max(altoLinea, destino.height());
        x = destino.right() + separacion + 1;
    }

    return y + altoLinea - geometry.y() + inferior;
}
