#include "ApiClient.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrlQuery>

namespace {
constexpr int kTimeoutMs = 8000;
// URL base usada por el APK Android y por defecto en escritorio. Debe apuntar
// a la IP LAN de la maquina que ejecuta triage_api (misma red Wi-Fi del movil).
// Se puede sobreescribir con la variable de entorno TRIAGE_API_URL.
constexpr const char* kApiBaseUrlPorDefecto = "http://192.168.1.129:8081";
}

#ifndef TRIAGE_API_URL_DEFAULT
#define TRIAGE_API_URL_DEFAULT "http://127.0.0.1:8081"
#endif

ApiClient::ApiClient(QObject* parent)
    : QObject(parent),
      baseUrl(qEnvironmentVariable("TRIAGE_API_URL",
                                   QString::fromLatin1(TRIAGE_API_URL_DEFAULT))) {
    if (baseUrl.endsWith('/')) {
        baseUrl.chop(1);
    }
    connect(&manager, &QNetworkAccessManager::finished, this, &ApiClient::onFinished);
}

void ApiClient::health() {
    get("/api/health", "health");
}

void ApiClient::login(const QString& username, const QString& password) {
    postJson("/api/login", QJsonObject{{"username", username}, {"password", password}}, "login");
}

void ApiClient::fetchCenters() {
    get("/api/centers", "centers");
}

void ApiClient::fetchPendingPatients(int centerId, bool silenciosa) {
    QNetworkRequest request(endpoint(QString("/api/centers/%1/pending").arg(centerId)));
    QNetworkReply* reply = manager.get(request);
    reply->setProperty("centerId", centerId);
    prepareReply(reply, silenciosa ? "pending-silent" : "pending");
}

void ApiClient::fetchAdmittedPatients(int centerId) {
    QNetworkRequest request(endpoint(QString("/api/centers/%1/admitted").arg(centerId)));
    QNetworkReply* reply = manager.get(request);
    reply->setProperty("centerId", centerId);
    prepareReply(reply, "admitted");
}

void ApiClient::fetchTrends(int centerId, int days) {
    QUrl url = endpoint(QString("/api/centers/%1/trends").arg(centerId));
    QUrlQuery query;
    query.addQueryItem("days", QString::number(qBound(1, days, 90)));
    url.setQuery(query);
    QNetworkRequest request(url);
    QNetworkReply* reply = manager.get(request);
    reply->setProperty("centerId", centerId);
    prepareReply(reply, "trends");
}

void ApiClient::createTempPatient(const QJsonObject& patient) {
    postJson("/api/temp-patients", patient, "create");
}

void ApiClient::admitPatient(int centerId, int tempId, const QString& cedula,
                             const QString& firstName, const QString& lastName) {
    postJson(QString("/api/centers/%1/admit/%2").arg(centerId).arg(tempId),
             QJsonObject{{"cedula", cedula},
                         {"first_name", firstName},
                         {"last_name", lastName}},
             "admit");
}

void ApiClient::dischargePatient(int centerId, const QString& cedula) {
    postJson(QString("/api/centers/%1/discharge/%2").arg(centerId).arg(cedula),
             QJsonObject{}, "discharge");
}

void ApiClient::dischargePatientById(int centerId, int patientId) {
    postJson(QString("/api/centers/%1/discharge-id/%2").arg(centerId).arg(patientId),
             QJsonObject{}, "discharge-id");
}

QUrl ApiClient::endpoint(const QString& path) const {
    return QUrl(baseUrl + path);
}

void ApiClient::get(const QString& path, const QString& operation) {
    QNetworkRequest request(endpoint(path));
    request.setRawHeader("Accept", "application/json");
    prepareReply(manager.get(request), operation);
}

void ApiClient::postJson(const QString& path, const QJsonObject& body, const QString& operation) {
    QNetworkRequest request(endpoint(path));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Accept", "application/json");
    prepareReply(manager.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact)), operation);
}

void ApiClient::prepareReply(QNetworkReply* reply, const QString& operation) {
    reply->setProperty("op", operation);
    auto* timer = new QTimer(reply);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, [reply]() {
        reply->setProperty("timedOut", true);
        reply->abort();
    });
    timer->start(kTimeoutMs);
    emit requestStarted(operation);
}

void ApiClient::fail(QNetworkReply* reply, const QString& message) {
    emit failed(reply->property("op").toString(), message);
    emit requestFinished();
    reply->deleteLater();
}

void ApiClient::onFinished(QNetworkReply* reply) {
    const QString operation = reply->property("op").toString();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray bytes = reply->readAll();

    if (reply->property("timedOut").toBool()) {
        fail(reply, "Tiempo de espera agotado al conectar con la API.");
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
    const bool jsonValido = parseError.error == QJsonParseError::NoError;
    const QJsonObject body = jsonValido ? doc.object() : QJsonObject{};

    if (operation == "create" && status == 409 && jsonValido &&
        body.value("status").toString() == QStringLiteral("duplicate")) {
        QString mensaje = body.value("message").toString();
        if (mensaje.isEmpty()) {
            mensaje = body.value("error").toString(
                "Este paciente ya se encuentra registrado en la cola de espera.");
        }
        emit duplicatePatient(mensaje);
        emit requestFinished();
        reply->deleteLater();
        return;
    }

    // Qt marca error también para respuestas HTTP 4xx/5xx; en ese caso el
    // cuerpo del servidor trae el detalle real y no debe descartarse.
    if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
        const QString texto = QString::fromUtf8(bytes).trimmed();
        QString detalle;
        if (status > 0) {
            QString servidor;
            if (jsonValido) {
                servidor = body.value("message").toString();
                if (servidor.isEmpty()) {
                    servidor = body.value("error").toString();
                }
            }
            if (servidor.isEmpty()) {
                servidor = texto;
            }
            if (servidor.isEmpty()) {
                servidor = reply->errorString();
            }
            detalle = QString("HTTP %1: %2").arg(status).arg(servidor);
        } else {
            detalle = "Error de conexión con la API: " + reply->errorString();
            if (!texto.isEmpty()) {
                detalle += QString(" — %1").arg(texto);
            }
        }
        fail(reply, detalle);
        return;
    }

    if (!jsonValido) {
        fail(reply, "Respuesta inválida de la API: " + parseError.errorString());
        return;
    }

    if (operation == "health") {
        emit healthOk();
    } else if (operation == "login") {
        const QJsonObject user = body.value("user").toObject();
        if (user.isEmpty()) {
            fail(reply, "La API no devolvió datos de usuario.");
            return;
        }
        emit loginOk(SesionCentro::fromJson(user));
    } else if (operation == "centers") {
        QVector<CentroInfo> centros;
        for (const QJsonValue& item : body.value("centers").toArray()) {
            centros.append(CentroInfo::fromJson(item.toObject()));
        }
        emit centersLoaded(centros);
    } else if (operation == "pending" || operation == "pending-silent") {
        QVector<PacienteTemp> pacientes;
        for (const QJsonValue& item : body.value("patients").toArray()) {
            pacientes.append(PacienteTemp::fromJson(item.toObject()));
        }
        emit pendingLoaded(reply->property("centerId").toInt(), pacientes);
    } else if (operation == "admitted") {
        QVector<PacienteIngresado> pacientes;
        for (const QJsonValue& item : body.value("patients").toArray()) {
            pacientes.append(PacienteIngresado::fromJson(item.toObject()));
        }
        emit admittedLoaded(reply->property("centerId").toInt(), pacientes);
    } else if (operation == "trends") {
        QVector<DatoTendencia> tendencias;
        for (const QJsonValue& item : body.value("trends").toArray()) {
            tendencias.append(DatoTendencia::fromJson(item.toObject()));
        }
        emit trendsLoaded(reply->property("centerId").toInt(), tendencias);
    } else if (operation == "create") {
        emit operationOk("Paciente registrado en la cola del centro.");
    } else if (operation == "admit") {
        emit operationOk("Paciente admitido correctamente.");
    } else if (operation == "discharge" || operation == "discharge-id") {
        emit operationOk("Paciente dado de alta correctamente.");
    }

    emit requestFinished();
    reply->deleteLater();
}
