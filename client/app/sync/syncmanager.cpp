#include "syncmanager.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QSqlQuery>

SyncManager::SyncManager(Database &database, TaskRepository *taskRepository, QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_taskRepository(taskRepository)
{
}

QString SyncManager::serverUrl() const
{
    return m_serverUrl;
}

void SyncManager::setServerUrl(const QString &url)
{
    if (m_serverUrl == url) {
        return;
    }
    m_serverUrl = url;
    emit serverUrlChanged();
}

QString SyncManager::deviceId() const
{
    return m_deviceId;
}

void SyncManager::setDeviceId(const QString &deviceId)
{
    if (m_deviceId == deviceId) {
        return;
    }
    m_deviceId = deviceId;
    emit deviceIdChanged();
}

QString SyncManager::pairingToken() const
{
    return m_pairingToken;
}

void SyncManager::setPairingToken(const QString &token)
{
    if (m_pairingToken == token) {
        return;
    }
    m_pairingToken = token;
    emit pairingTokenChanged();
}

void SyncManager::pull()
{
    if (m_deviceId.isEmpty() || m_pairingToken.isEmpty()) {
        emit syncFinished(false, "Device credentials missing");
        return;
    }

    const qint64 since = getLastServerTime();
    const QUrl url(m_serverUrl + "/sync/pull?since=" + QString::number(since));
    QNetworkRequest request(url);
    request.setRawHeader("X-Device-Id", m_deviceId.toUtf8());
    request.setRawHeader("X-Pairing-Token", m_pairingToken.toUtf8());

    auto reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray body = reply->readAll();
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit syncFinished(false, reply->errorString());
            return;
        }

        const auto json = QJsonDocument::fromJson(body);
        if (!json.isObject()) {
            emit syncFinished(false, "Invalid response");
            return;
        }

        const QJsonObject data = json.object().value("data").toObject();
        const QJsonArray changes = data.value("changes").toArray();
        const qint64 serverTime = static_cast<qint64>(data.value("server_time").toDouble());

        for (const auto &item : changes) {
            applyChange(item.toObject());
        }

        setLastServerTime(serverTime);
        emit syncFinished(true, "Pull complete");
    });
}

void SyncManager::push()
{
    emit syncFinished(true, "Push not implemented yet");
}

void SyncManager::applyChange(const QJsonObject &change)
{
    const QString entity = change.value("entity").toString();
    const QString op = change.value("op").toString();
    const QJsonObject payload = change.value("payload_json").toObject();

    if (entity == "task") {
        Task task;
        task.id = payload.value("id").toString();
        task.title = payload.value("title").toString();
        task.description = payload.value("description").toString();
        task.status = payload.value("status").toString();
        task.priority = payload.value("priority").toInt();
        task.startAt = static_cast<qint64>(payload.value("start_at").toDouble());
        task.dueAt = static_cast<qint64>(payload.value("due_at").toDouble());
        task.estimateMinutes = payload.value("estimate_minutes").toInt();
        task.actualMinutes = payload.value("actual_minutes").toInt();
        task.progress = payload.value("progress").toInt();
        task.createdAt = static_cast<qint64>(payload.value("created_at").toDouble());
        task.updatedAt = static_cast<qint64>(payload.value("updated_at").toDouble());
        task.deleted = payload.value("deleted").toInt();

        if (op == "delete" || task.deleted == 1) {
            m_taskRepository->markDeleted(task.id, task.updatedAt);
        } else {
            m_taskRepository->upsert(task);
        }
    }
}

qint64 SyncManager::getLastServerTime() const
{
    QSqlQuery query(m_database.connection());
    query.prepare("SELECT value FROM sync_state WHERE key = 'last_server_time'");
    if (!query.exec()) {
        return 0;
    }
    if (query.next()) {
        return query.value(0).toLongLong();
    }
    return 0;
}

void SyncManager::setLastServerTime(qint64 value)
{
    QSqlQuery query(m_database.connection());
    query.prepare("INSERT INTO sync_state (key, value) VALUES ('last_server_time', :value) "
                  "ON CONFLICT(key) DO UPDATE SET value = excluded.value");
    query.bindValue(":value", QString::number(value));
    query.exec();
}
