#include "changelogrepository.h"

#include <QSqlQuery>
#include <QUuid>

#include "db/database.h"

ChangeLogRepository::ChangeLogRepository(Database &database)
    : m_database(database)
{
}

bool ChangeLogRepository::addChangeLog(const QString &entity, const QString &entityId, const QString &op,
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

QVector<QVariantMap> ChangeLogRepository::listPendingChanges() const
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

bool ChangeLogRepository::markChangesPushed(const QStringList &ids)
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

bool ChangeLogRepository::setSyncState(const QString &key, const QString &value)
{
    QSqlQuery query(m_database.connection());
    query.prepare("INSERT INTO sync_state (key, value) VALUES (:key, :value) "
                  "ON CONFLICT(key) DO UPDATE SET value = excluded.value");
    query.bindValue(":key", key);
    query.bindValue(":value", value);
    return query.exec();
}

QString ChangeLogRepository::getSyncState(const QString &key) const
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
