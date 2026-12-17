#pragma once

#include <QWidget>
#include <QString>
#include <QImage>

class QrPacienteWidget : public QWidget
{
    Q_OBJECT
public:
    explicit QrPacienteWidget(QWidget* parent = nullptr);
    void setDatosPaciente(const QString& nombre, const QString& apellido,
                          int edad, const QString& factoresRiesgo,
                          const QString& area, const QString& sintomas,
                          int nivelTriaje);
    QImage getQrImage() const;

    QSize sizeHint() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int ancho) const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_payload;
    QImage m_qrImage;
    int m_modulos = 0;
    void generarQr();
};
