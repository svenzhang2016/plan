#include "taskrepository.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QUuid>

#include "db/database.h"

TaskRepository::TaskRepository(Database &database)
    : m_database(database)
{
}

QVector<Task> TaskRepository::listActive() const
{
    QVector<Task> tasks;
    QSqlQuery query(m_database.connection());
    query.prepare("SELECT id, title, description, status, priority, start_at, due_at, "
                  "estimate_minutes, actual_minutes, progress, created_at, updated_at, deleted "
                  "FROM task WHERE deleted = 0 ORDER BY updated_at DESC");

    if (!query.exec()) {
        return tasks;
    }

    while (query.next()) {
        Task task;
        task.id = query.value(0).toString();
        task.title = query.value(1).toString();
        task.description = query.value(2).toString();
        task.status = query.value(3).toString();
        task.priority = query.value(4).toInt();
        task.startAt = query.value(5).toLongLong();
        task.dueAt = query.value(6).toLongLong();
        task.estimateMinutes = query.value(7).toInt();
        task.actualMinutes = query.value(8).toInt();
        task.progress = query.value(9).toInt();
        task.createdAt = query.value(10).toLongLong();
        task.updatedAt = query.value(11).toLongLong();
        task.deleted = query.value(12).toInt();
        tasks.push_back(task);
    }

    return tasks;
}

std::optional<Task> TaskRepository::getById(const QString &taskId) const
{
    QSqlQuery query(m_database.connection());
    query.prepare("SELECT id, title, description, status, priority, start_at, due_at, "
                  "estimate_minutes, actual_minutes, progress, created_at, updated_at, deleted "
                  "FROM task WHERE id = :id");
    query.bindValue(":id", taskId);

    if (!query.exec() || !query.next()) {
        return std::nullopt;
    }

    Task task;
    task.id = query.value(0).toString();
    task.title = query.value(1).toString();
    task.description = query.value(2).toString();
    task.status = query.value(3).toString();
    task.priority = query.value(4).toInt();
    task.startAt = query.value(5).toLongLong();
    task.dueAt = query.value(6).toLongLong();
    task.estimateMinutes = query.value(7).toInt();
    task.actualMinutes = query.value(8).toInt();
    task.progress = query.value(9).toInt();
    task.createdAt = query.value(10).toLongLong();
    task.updatedAt = query.value(11).toLongLong();
    task.deleted = query.value(12).toInt();
    return task;
}

bool TaskRepository::upsert(const Task &task)
{
    QSqlQuery query(m_database.connection());
    query.prepare(
        "INSERT INTO task (id, title, description, status, priority, start_at, due_at, "
        "estimate_minutes, actual_minutes, progress, created_at, updated_at, deleted) "
        "VALUES (:id, :title, :description, :status, :priority, :start_at, :due_at, "
        ":estimate_minutes, :actual_minutes, :progress, :created_at, :updated_at, :deleted) "
        "ON CONFLICT(id) DO UPDATE SET "
        "title=excluded.title, description=excluded.description, status=excluded.status, "
        "priority=excluded.priority, start_at=excluded.start_at, due_at=excluded.due_at, "
        "estimate_minutes=excluded.estimate_minutes, actual_minutes=excluded.actual_minutes, "
        "progress=excluded.progress, created_at=excluded.created_at, updated_at=excluded.updated_at, "
        "deleted=excluded.deleted"
    );

    query.bindValue(":id", task.id);
    query.bindValue(":title", task.title);
    query.bindValue(":description", task.description);
    query.bindValue(":status", task.status);
    query.bindValue(":priority", task.priority);
    query.bindValue(":start_at", task.startAt);
    query.bindValue(":due_at", task.dueAt);
    query.bindValue(":estimate_minutes", task.estimateMinutes);
    query.bindValue(":actual_minutes", task.actualMinutes);
    query.bindValue(":progress", task.progress);
    query.bindValue(":created_at", task.createdAt);
    query.bindValue(":updated_at", task.updatedAt);
    query.bindValue(":deleted", task.deleted);

    return query.exec();
}

bool TaskRepository::markDeleted(const QString &taskId, qint64 updatedAt)
{
    QSqlQuery query(m_database.connection());
    query.prepare("UPDATE task SET deleted = 1, updated_at = :updated_at WHERE id = :id");
    query.bindValue(":updated_at", updatedAt);
    query.bindValue(":id", taskId);
    return query.exec();
}

bool TaskRepository::addChangeLog(const QString &entity, const QString &entityId, const QString &op,
                                  const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt,
                                  const QString &deviceId)
{
    QSqlQuery query(m_database.connection());
    query.prepare(
        "INSERT INTO change_log (id, entity, entity_id, op, payload_json, updated_at, client_updated_at, device_id, pushed) "
        "VALUES (:id, :entity, :entity_id, :op, :payload_json, :updated_at, :client_updated_at, :device_id, 0)"
    );
    query.bindValue(":id", QUuid::createUuid().toString(QUuid::WithoutBraces));
    query.bindValue(":entity", entity);
    query.bindValue(":entity_id", entityId);
    query.bindValue(":op", op);
    query.bindValue(":payload_json", payloadJson);
    query.bindValue(":updated_at", updatedAt);
    query.bindValue(":client_updated_at", clientUpdatedAt);
    query.bindValue(":device_id", deviceId);

    return query.exec();
}

QVector<QVariantMap> TaskRepository::listPendingChanges() const
{
    QVector<QVariantMap> changes;
    QSqlQuery query(m_database.connection());
    query.prepare("SELECT id, entity, entity_id, op, payload_json, client_updated_at FROM change_log WHERE pushed = 0 ORDER BY updated_at ASC");
    if (!query.exec()) {
        return changes;
    }

    while (query.next()) {
        QVariantMap item;
        item["id"] = query.value(0).toString();
        item["entity"] = query.value(1).toString();
        item["entity_id"] = query.value(2).toString();
        item["op"] = query.value(3).toString();
        item["payload_json"] = query.value(4).toString();
        item["client_updated_at"] = query.value(5).toLongLong();
        changes.push_back(item);
    }

    return changes;
}

bool TaskRepository::markChangesPushed(const QStringList &ids)
{
    if (ids.isEmpty()) {
        return true;
    }

    QStringList placeholders;
    for (int i = 0; i < ids.size(); ++i) {
        placeholders << QString("?");
    }

    const QString sql = "UPDATE change_log SET pushed = 1 WHERE id IN (" + placeholders.join(",") + ")";
    QSqlQuery query(m_database.connection());
    query.prepare(sql);
    for (const auto &id : ids) {
        query.addBindValue(id);
    }
    return query.exec();
}

bool TaskRepository::setSyncState(const QString &key, const QString &value)
{
    QSqlQuery query(m_database.connection());
    query.prepare("INSERT INTO sync_state (key, value) VALUES (:key, :value) "
                  "ON CONFLICT(key) DO UPDATE SET value = excluded.value");
    query.bindValue(":key", key);
    query.bindValue(":value", value);
    return query.exec();
}

QString TaskRepository::getSyncState(const QString &key) const
{
    QSqlQuery query(m_database.connection());
    query.prepare("SELECT value FROM sync_state WHERE key = :key");
    query.bindValue(":key", key);
    if (!query.exec()) {
        return {};
    }
    if (query.next()) {
        return query.value(0).toString();
    }
    return {};
}
