#include "QrPacienteWidget.hpp"

#include <QPainter>
#include <QPaintEvent>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>

#include <qrencode.h>

QrPacienteWidget::QrPacienteWidget(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(200, 200);
}

void QrPacienteWidget::setDatosPaciente(const QString& nombre, const QString& apellido,
                                         int edad, const QString& factoresRiesgo,
                                         const QString& area, const QString& sintomas,
                                         int nivelTriaje)
{
    // Generamos un texto formateado con saltos de línea para que sea legible
    // al escanearlo con la cámara de cualquier teléfono inteligente.
    QString nivelRom = "V";
    if (nivelTriaje == 1) nivelRom = "I";
    else if (nivelTriaje == 2) nivelRom = "II";
    else if (nivelTriaje == 3) nivelRom = "III";
    else if (nivelTriaje == 4) nivelRom = "IV";

    m_payload = QString(
        "🚑 PACIENTE TRIAGEME 🚑\n"
        "------------------------\n"
        "👤 Nombre: %1\n"
        "👤 Apellido: %2\n"
        "🎂 Edad: %3 años\n"
        "⚠️ Nivel: %4\n"
        "📍 Área: %5\n"
        "🩺 Síntomas: %6\n"
        "❤️ Factores: %7"
    ).arg(
        nombre.trimmed().isEmpty() ? "N/A" : nombre.trimmed(),
        apellido.trimmed().isEmpty() ? "N/A" : apellido.trimmed()
    ).arg(edad).arg(nivelRom).arg(
        area.trimmed().isEmpty() ? "General" : area.trimmed(),
        sintomas.trimmed().isEmpty() ? "Ninguno" : sintomas.trimmed(),
        factoresRiesgo.trimmed().isEmpty() ? "Ninguno" : factoresRiesgo.trimmed()
    );

    generarQr();
    update();
}

void QrPacienteWidget::generarQr()
{
    if (m_payload.isEmpty()) return;

    QRcode* qr = QRcode_encodeString(m_payload.toUtf8().constData(),
                                     0, QR_ECLEVEL_Q, QR_MODE_8, 1);

    if (!qr) {
        qWarning() << "Error generando QR";
        return;
    }

    const int size = qr->width;
    // CORRECCIÓN: Usar Format_RGB32 en lugar de Format_Mono
    QImage img(size, size, QImage::Format_RGB32);
    img.fill(Qt::white);

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            // Si el bit está encendido, pintamos de negro
            if (qr->data[y * size + x] & 0x01) {
                img.setPixel(x, y, qRgb(0, 0, 0));
            }
        }
    }

    // Escalamos la imagen a un tamaño mayor de una vez con FastTransformation
    // para que los bordes queden perfectamente nítidos (escaneables).
    m_qrImage = img.scaled(400, 400, Qt::KeepAspectRatio, Qt::FastTransformation);
    
    QRcode_free(qr);
}

QImage QrPacienteWidget::getQrImage() const
{
    return m_qrImage;
}

void QrPacienteWidget::paintEvent(QPaintEvent*)
{
    if (m_qrImage.isNull()) return;

    QPainter p(this);
    // CORRECCIÓN: NO usar Antialiasing para evitar que el QR salga borroso

    const int margin = 20;
    const int side = qMin(width(), height()) - 2 * margin;
    if (side <= 0) return;

    // Centrar la imagen en el widget
    int drawX = (width() - m_qrImage.width()) / 2;
    int drawY = (height() - m_qrImage.height()) / 2;
    
    p.drawImage(drawX, drawY, m_qrImage);
}
