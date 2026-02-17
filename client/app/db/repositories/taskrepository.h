#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <QVariant>
#include <QVariantMap>
#include <QtGlobal>
#include <optional>
#include <QSqlDatabase>
#include <QVector>

struct Task
{
    QString id;
    QString title;
    QString description;
    QString status;
    int priority = 0;
    qint64 startAt = 0;
    qint64 dueAt = 0;
    int estimateMinutes = 0;
    int actualMinutes = 0;
    int progress = 0;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
    int deleted = 0;
};

class Database;

class TaskRepository
{
public:
    explicit TaskRepository(Database &database);

    QVector<Task> listActive() const;
    std::optional<Task> getById(const QString &taskId) const;
    bool upsert(const Task &task);
    bool markDeleted(const QString &taskId, qint64 updatedAt);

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
