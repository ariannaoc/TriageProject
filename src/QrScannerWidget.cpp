#include "QrScannerWidget.hpp"
#include <QImage>
#include <QDebug>
#include <zbar.h>

QrScannerWidget::QrScannerWidget(QWidget* parent) : QWidget(parent) {}

QString QrScannerWidget::scanFromFile(const QString& filePath) {
    QImage image(filePath);
    if (image.isNull()) {
        emit scanFailed("No se pudo cargar la imagen.");
        return QString();
    }
    QImage gray = image.convertToFormat(QImage::Format_Grayscale8);
    zbar::ImageScanner scanner;
    scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);
    zbar::Image zbarImage(gray.width(), gray.height(), "Y800", gray.bits(), gray.sizeInBytes());
    
    int n = scanner.scan(zbarImage);
    if (n == 0) {
        emit scanFailed("No se detectó ningún código QR en la imagen.");
        return QString();
    }
    for (zbar::Image::SymbolIterator symbol = zbarImage.symbol_begin(); symbol != zbarImage.symbol_end(); ++symbol) {
        if (symbol->get_type() == zbar::ZBAR_QRCODE) {
            QString data = QString::fromStdString(symbol->get_data());
            emit qrDecoded(data);
            return data;
        }
    }
    emit scanFailed("No se encontró un código QR válido.");
    return QString();
}
