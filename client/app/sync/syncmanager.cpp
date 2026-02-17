#include "syncmanager.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

SyncManager::SyncManager(Database &database, TaskRepository *taskRepository,
                         CalendarEventRepository *calendarEventRepository,
                         TaskDependencyRepository *taskDependencyRepository,
                         ChangeLogRepository *changeLogRepository,
                         QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_taskRepository(taskRepository)
    , m_calendarEventRepository(calendarEventRepository)
    , m_taskDependencyRepository(taskDependencyRepository)
    , m_changeLogRepository(changeLogRepository)
{
}

bool SyncManager::appendChangeLog(const QString &entity, const QString &entityId, const QString &op,
                                  const QJsonObject &payload, qint64 updatedAt, qint64 clientUpdatedAt)
{
    if (!m_changeLogRepository) {
        return false;
    }

    const QString payloadJson = QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact));
    return m_changeLogRepository->addChangeLog(entity, entityId, op, payloadJson,
                                               updatedAt, clientUpdatedAt, "local");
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
    if (!m_changeLogRepository) {
        emit syncFinished(false, "Change log storage unavailable");
        return;
    }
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
    if (!m_changeLogRepository) {
        emit syncFinished(false, "Change log storage unavailable");
        return;
    }
    if (m_deviceId.isEmpty() || m_pairingToken.isEmpty()) {
        emit syncFinished(false, "Device credentials missing");
        return;
    }

    const auto pending = m_changeLogRepository->listPendingChanges();
    if (pending.isEmpty()) {
        emit syncFinished(true, "No local changes");
        return;
    }

    QJsonArray changes;
    QStringList changeIds;
    for (const auto &item : pending) {
        QJsonObject change;
        change["id"] = item.value("id").toString();
        change["entity"] = item.value("entity").toString();
        change["entity_id"] = item.value("entity_id").toString();
        change["op"] = item.value("op").toString();
        change["payload"] = QJsonDocument::fromJson(item.value("payload_json").toString().toUtf8()).object();
        change["client_updated_at"] = static_cast<qint64>(item.value("client_updated_at").toLongLong());
        changes.append(change);
        changeIds.append(item.value("id").toString());
    }

    QJsonObject payload;
    payload["changes"] = changes;

    QNetworkRequest request(QUrl(m_serverUrl + "/sync/push"));
    request.setRawHeader("X-Device-Id", m_deviceId.toUtf8());
    request.setRawHeader("X-Pairing-Token", m_pairingToken.toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto reply = m_network.post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, changeIds]() {
        const QByteArray body = reply->readAll();
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit syncFinished(false, reply->errorString());
            return;
        }

        const auto json = QJsonDocument::fromJson(body).object();
        const QJsonObject data = json.value("data").toObject();
        const qint64 serverTime = static_cast<qint64>(data.value("server_time").toDouble());
        m_changeLogRepository->markChangesPushed(changeIds);
        m_changeLogRepository->setSyncState("last_server_time", QString::number(serverTime));
        emit syncFinished(true, "Push complete");
    });
}

void SyncManager::setCredentials(const QString &serverUrl, const QString &deviceId, const QString &pairingToken)
{
    setServerUrl(serverUrl);
    setDeviceId(deviceId);
    setPairingToken(pairingToken);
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

    if (entity == "calendar_event" && m_calendarEventRepository) {
        CalendarEvent event;
        event.id = payload.value("id").toString();
        event.taskId = payload.value("task_id").toString();
        event.title = payload.value("title").toString();
        event.startAt = static_cast<qint64>(payload.value("start_at").toDouble());
        event.endAt = static_cast<qint64>(payload.value("end_at").toDouble());
        event.allDay = payload.value("all_day").toInt();
        event.createdAt = static_cast<qint64>(payload.value("created_at").toDouble());
        event.updatedAt = static_cast<qint64>(payload.value("updated_at").toDouble());
        event.deleted = payload.value("deleted").toInt();

        if (op == "delete") {
            event.deleted = 1;
        }

        m_calendarEventRepository->upsert(event);
    }

    if (entity == "task_dependency" && m_taskDependencyRepository) {
        TaskDependency dep;
        dep.id = payload.value("id").toString();
        dep.taskId = payload.value("task_id").toString();
        dep.dependsOnTaskId = payload.value("depends_on_task_id").toString();
        dep.createdAt = static_cast<qint64>(payload.value("created_at").toDouble());
        dep.updatedAt = static_cast<qint64>(payload.value("updated_at").toDouble());
        dep.deleted = payload.value("deleted").toInt();

        if (op == "delete") {
            dep.deleted = 1;
        }

        m_taskDependencyRepository->upsert(dep);
    }
}

qint64 SyncManager::getLastServerTime() const
{
    const QString value = m_changeLogRepository->getSyncState("last_server_time");
    if (value.isEmpty()) {
        return 0;
    }
    return value.toLongLong();
}

void SyncManager::setLastServerTime(qint64 value)
{
    m_changeLogRepository->setSyncState("last_server_time", QString::number(value));
}
