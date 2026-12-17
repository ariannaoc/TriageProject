#include "QrScannerWidget.hpp"

#include <QDebug>
#include <QImage>

#include <cstring>

#ifdef HAVE_ZBAR
#include <zbar.h>
#endif

#ifdef HAVE_QUIRC
extern "C" {
#include "quirc.h"
}
#endif

QrScannerWidget::QrScannerWidget(QWidget* parent) : QWidget(parent) {}

QString QrScannerWidget::scanImage(const QImage& image) {
    if (image.isNull() || image.width() == 0 || image.height() == 0) {
        emit scanFailed("No se pudo cargar la imagen.");
        return QString();
    }

    QImage preparada = image;
    constexpr int kAnchoMaximoEscaneo = 640;
    if (preparada.width() > kAnchoMaximoEscaneo) {
        preparada = preparada.scaledToWidth(kAnchoMaximoEscaneo,
                                            Qt::SmoothTransformation);
    }
    const QImage gray = preparada.convertToFormat(QImage::Format_Grayscale8);
    if (gray.isNull() || gray.width() == 0 || gray.height() == 0 || gray.bits() == nullptr) {
        emit scanFailed("La imagen no se pudo convertir para el escaneo.");
        return QString();
    }

#if defined(HAVE_ZBAR)
    zbar::ImageScanner scanner;
    scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);
    zbar::Image zbarImage(gray.width(), gray.height(), "Y800", gray.bits(),
                          gray.sizeInBytes());

    const int detectados = scanner.scan(zbarImage);
    if (detectados == 0) {
        emit scanFailed("No se detectó ningún código QR en la imagen.");
        return QString();
    }
    for (zbar::Image::SymbolIterator symbol = zbarImage.symbol_begin();
         symbol != zbarImage.symbol_end(); ++symbol) {
        if (symbol->get_type() == zbar::ZBAR_QRCODE) {
            const QString data = QString::fromStdString(symbol->get_data());
            emit qrDecoded(data);
            return data;
        }
    }
    emit scanFailed("No se encontró un código QR válido.");
    return QString();
#elif defined(HAVE_QUIRC)
    quirc* decoder = quirc_new();
    if (decoder == nullptr) {
        emit scanFailed("No se pudo inicializar el decodificador QR.");
        return QString();
    }
    if (quirc_resize(decoder, gray.width(), gray.height()) < 0) {
        quirc_destroy(decoder);
        emit scanFailed("No se pudo preparar la imagen para el escaneo.");
        return QString();
    }

    int ancho = 0;
    int alto = 0;
    uint8_t* buffer = quirc_begin(decoder, &ancho, &alto);
    if (buffer == nullptr) {
        quirc_destroy(decoder);
        emit scanFailed("No se pudo preparar la imagen para el escaneo.");
        return QString();
    }
    for (int y = 0; y < alto; ++y) {
        std::memcpy(buffer + static_cast<size_t>(y) * ancho,
                    gray.constScanLine(y), static_cast<size_t>(ancho));
    }
    quirc_end(decoder);

    QString resultado;
    const int cantidad = quirc_count(decoder);
    for (int i = 0; i < cantidad && resultado.isEmpty(); ++i) {
        quirc_code codigo;
        quirc_data datos;
        quirc_extract(decoder, i, &codigo);

        if (quirc_decode(&codigo, &datos) == QUIRC_SUCCESS) {
            resultado = QString::fromUtf8(
                reinterpret_cast<const char*>(datos.payload), datos.payload_len);
            break;
        }

        // Reintento para imágenes espejadas (cámara frontal).
        quirc_flip(&codigo);
        if (quirc_decode(&codigo, &datos) == QUIRC_SUCCESS) {
            resultado = QString::fromUtf8(
                reinterpret_cast<const char*>(datos.payload), datos.payload_len);
        }
    }

    quirc_destroy(decoder);

    if (resultado.isEmpty()) {
        emit scanFailed("No se encontró un código QR válido.");
        return QString();
    }

    emit qrDecoded(resultado);
    return resultado;
#else
    emit scanFailed("Esta plataforma no tiene decodificador QR disponible.");
    return QString();
#endif
}

QString QrScannerWidget::scanFromFile(const QString& filePath) {
    const QImage image(filePath);
    return scanImage(image);
}
