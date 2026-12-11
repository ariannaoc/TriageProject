#include "WidgetQr.hpp"
#include <QVBoxLayout>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPixmap>
#include <QUrlQuery>

WidgetQr::WidgetQr(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    lblTexto = new QLabel("Escanear al llegar al centro.", this);
    lblTexto->setAlignment(Qt::AlignCenter);
    lblTexto->setStyleSheet("font-size: 10px; color: #666;");

    lblImagen = new QLabel(this);
    lblImagen->setAlignment(Qt::AlignCenter);
    lblImagen->setFixedSize(140, 140);
    lblImagen->setStyleSheet("border: 1px solid #ddd; background: white;");

    layout->addWidget(lblImagen, 0, Qt::AlignCenter);
    layout->addWidget(lblTexto);

    manager = new QNetworkAccessManager(this);

    connect(manager, &QNetworkAccessManager::finished, this, [this](QNetworkReply* reply) {
        if (reply->error() == QNetworkReply::NoError) {
            QPixmap pix;
            pix.loadFromData(reply->readAll());
            lblImagen->setPixmap(pix.scaled(140, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            lblImagen->setText("Error QR");
        }
        reply->deleteLater();
    });
}

void WidgetQr::generarQr(const QString& cedula, int nivelTriaje, int centroId) {
    QJsonObject json;
    json["cedula"] = cedula;
    json["nivel"] = nivelTriaje;
    json["centro_id"] = centroId;
    QString data = QJsonDocument(json).toJson(QJsonDocument::Compact);
    
    QUrl url("https://api.qrserver.com/v1/create-qr-code/");
    QUrlQuery query;
    query.addQueryItem("size", "140x140");
    query.addQueryItem("data", data);
    url.setQuery(query);

    manager->get(QNetworkRequest(url));
}
