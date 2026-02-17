#pragma once

#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>
#include <QtGlobal>

class Database;

class ChangeLogRepository
{
public:
    explicit ChangeLogRepository(Database &database);

    bool addChangeLog(const QString &entity, const QString &entityId, const QString &op,
                      const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt,
                      const QString &deviceId);
    QVector<QVariantMap> listPendingChanges() const;
    bool markChangesPushed(const QStringList &ids);
    bool setSyncState(const QString &key, const QString &value);
    QString getSyncState(const QString &key) const;

private:
    Database &m_database;
};
