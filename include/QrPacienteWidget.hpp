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

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_payload;
    QImage m_qrImage;
    void generarQr();
};
