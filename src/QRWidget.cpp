#include "QRWidget.hpp"
#include "qrcodegen.hpp"
#include <QImage>
#include <QPainter>
#include <QPixmap>

QRWidget::QRWidget(QWidget* parent) : QLabel(parent) {
    setFixedSize(200, 200); // Tamaño fijo para el QR
    setStyleSheet("background-color: white;");
}

void QRWidget::setData(const QString& data) {
    // Generar QR con corrección de error Media (balance entre tamaño y robustez)
    qrcodegen::QrCode qr = qrcodegen::QrCode::encodeText(data.toUtf8().constData(), qrcodegen::QrCode::Ecc::MEDIUM);
    
    // Escalar cada módulo del QR a 8x8 píxeles
    int scale = 8;
    int size = qr.getSize();
    QImage image(size * scale, size * scale, QImage::Format_RGB32);
    image.fill(Qt::white);
    
    QPainter painter(&image);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::black);
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (qr.getModule(x, y)) {
                painter.drawRect(x * scale, y * scale, scale, scale);
            }
        }
    }
    
    setPixmap(QPixmap::fromImage(image));
}
