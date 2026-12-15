#pragma once
#include <QWidget>
#include <QString>

class QrScannerWidget : public QWidget {
    Q_OBJECT
public:
    explicit QrScannerWidget(QWidget* parent = nullptr);
    QString scanFromFile(const QString& filePath);
signals:
    void qrDecoded(const QString& text);
    void scanFailed(const QString& error);
};
