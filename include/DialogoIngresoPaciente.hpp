#pragma once

#include <QDialog>
#include <QString>

class QLineEdit;
class QResizeEvent;

/// Diálogo modal para revisar y corregir los datos del paciente antes de
/// enviar la petición de admisión a la API.
class DialogoIngresoPaciente : public QDialog {
    Q_OBJECT

public:
    explicit DialogoIngresoPaciente(const QString& cedula,
                                    const QString& nombre,
                                    const QString& apellido,
                                    QWidget* parent = nullptr);

    QString cedula() const;
    QString nombre() const;
    QString apellido() const;

public slots:
    void accept() override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QLineEdit* campoCedula;
    QLineEdit* campoNombre;
    QLineEdit* campoApellido;
};
