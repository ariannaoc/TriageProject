#pragma once
#include <QLabel>
#include <QString>

class QRWidget : public QLabel {
    Q_OBJECT
public:
    explicit QRWidget(QWidget* parent = nullptr);
    void setData(const QString& data);
};
