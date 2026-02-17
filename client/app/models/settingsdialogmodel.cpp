#include "settingsdialogmodel.h"

#include "db/database.h"
#include "db/repositories/changelogrepository.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

SettingsModel::SettingsModel(Database &database, ChangeLogRepository *changeLogRepository, QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_changeLogRepository(changeLogRepository)
{
}

QString SettingsModel::statusMessage() const
{
    return m_statusMessage;
}

bool SettingsModel::statusOk() const
{
    return m_statusOk;
}

void SettingsModel::setStatus(bool ok, const QString &message)
{
    m_statusOk = ok;
    m_statusMessage = message;
    emit statusChanged();
}

void SettingsModel::saveCredentials(const QString &serverUrl, const QString &deviceId, const QString &pairingToken)
{
    if (!m_changeLogRepository) {
        setStatus(false, "Storage unavailable");
        return;
    }

    m_changeLogRepository->setSyncState("server_url", serverUrl);
    m_changeLogRepository->setSyncState("device_id", deviceId);
    m_changeLogRepository->setSyncState("pairing_token", pairingToken);
    setStatus(true, "Saved credentials");
}

void SettingsModel::loadCredentials()
{
    if (!m_changeLogRepository) {
        setStatus(false, "Storage unavailable");
        return;
    }

    const QString serverUrl = m_changeLogRepository->getSyncState("server_url");
    const QString deviceId = m_changeLogRepository->getSyncState("device_id");
    const QString pairingToken = m_changeLogRepository->getSyncState("pairing_token");

    if (!serverUrl.isEmpty() || !deviceId.isEmpty() || !pairingToken.isEmpty()) {
        emit credentialsPaired(serverUrl, deviceId, pairingToken);
    }
}

void SettingsModel::pairDevice(const QString &serverUrl)
{
    if (serverUrl.isEmpty()) {
        setStatus(false, "Server URL required");
        return;
    }

    auto manager = new QNetworkAccessManager(this);
    QNetworkRequest request(QUrl(serverUrl + "/pair"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject payload;
    payload["device_name"] = "PlanClient";
    payload["platform"] = "desktop";

    auto reply = manager->post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, serverUrl]() {
        const QByteArray body = reply->readAll();
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            setStatus(false, reply->errorString());
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(body).object();
        const QJsonObject data = root.value("data").toObject();
        const QString deviceId = data.value("device_id").toString();
        const QString pairingToken = data.value("pairing_token").toString();

        if (deviceId.isEmpty() || pairingToken.isEmpty()) {
            setStatus(false, "Pairing failed");
            return;
        }

        saveCredentials(serverUrl, deviceId, pairingToken);
        emit credentialsPaired(serverUrl, deviceId, pairingToken);
    });
}
