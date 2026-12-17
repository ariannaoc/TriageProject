#include "QrPacienteWidget.hpp"

#include <QPainter>
#include <QPaintEvent>
#include <QSizePolicy>

#include "libs/qrcodegen.hpp"

QrPacienteWidget::QrPacienteWidget(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(180, 180);
    setMaximumSize(420, 420);
    QSizePolicy politica(QSizePolicy::Expanding, QSizePolicy::Preferred);
    politica.setHeightForWidth(true);
    setSizePolicy(politica);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: white;");
}

QSize QrPacienteWidget::sizeHint() const
{
    return QSize(280, 280);
}

bool QrPacienteWidget::hasHeightForWidth() const
{
    return true;
}

int QrPacienteWidget::heightForWidth(int ancho) const
{
    return ancho;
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

    const QString edadTexto = edad > 0
        ? QString("%1 años").arg(edad)
        : QStringLiteral("No informada");
    m_payload = QString(
        "🚑 PACIENTE TRIAGEME 🚑\n"
        "------------------------\n"
        "👤 Nombre: %1\n"
        "👤 Apellido: %2\n"
        "🎂 Edad: %3\n"
        "⚠️ Nivel: %4\n"
        "📍 Área: %5\n"
        "🩺 Síntomas: %6\n"
        "❤️ Factores: %7"
    ).arg(
        nombre.trimmed().isEmpty() ? "N/A" : nombre.trimmed(),
        apellido.trimmed().isEmpty() ? "N/A" : apellido.trimmed()
    ).arg(edadTexto).arg(nivelRom).arg(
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

    // qrcodegen es portable y se compila igual en escritorio y Android.
    const qrcodegen::QrCode qr = qrcodegen::QrCode::encodeText(
        m_payload.toUtf8().constData(), qrcodegen::QrCode::Ecc::QUARTILE);

    m_modulos = qr.getSize();
    if (m_modulos <= 0) {
        m_qrImage = QImage();
        return;
    }

    // Garantiza al menos 1 píxel por módulo más la zona de silencio.
    const int minimo = qBound(180, m_modulos + 8, 360);
    setMinimumSize(minimo, minimo);

    // Guardamos la matriz nativa (1 píxel por módulo) y escalamos al pintar con
    // un factor entero para que los módulos queden nítidos y escaneables.
    QImage img(m_modulos, m_modulos, QImage::Format_RGB32);
    img.fill(Qt::white);
    for (int y = 0; y < m_modulos; ++y) {
        for (int x = 0; x < m_modulos; ++x) {
            if (qr.getModule(x, y)) {
                img.setPixel(x, y, qRgb(0, 0, 0));
            }
        }
    }

    m_qrImage = img;
}

QImage QrPacienteWidget::getQrImage() const
{
    return m_qrImage;
}

void QrPacienteWidget::paintEvent(QPaintEvent*)
{
    if (m_qrImage.isNull() || m_modulos <= 0) return;

    QPainter p(this);
    // Sin antialiasing: los módulos deben quedar con bordes rectos.
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.fillRect(rect(), Qt::white);

    const int quietZone = 4;  // módulos blancos exigidos alrededor del QR
    const int disponible = qMin(width(), height());
    const int escala = qMax(1, disponible / (m_modulos + quietZone * 2));
    const int ladoConMargen = (m_modulos + quietZone * 2) * escala;
    const int origenX = (width() - ladoConMargen) / 2 + quietZone * escala;
    const int origenY = (height() - ladoConMargen) / 2 + quietZone * escala;

    const QRect destino(origenX, origenY, m_modulos * escala, m_modulos * escala);
    p.drawImage(destino, m_qrImage);
}
