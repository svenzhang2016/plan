#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

struct TaskDependency
{
    QString id;
    QString taskId;
    QString dependsOnTaskId;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
    int deleted = 0;
};

class Database;

class TaskDependencyRepository
{
public:
    explicit TaskDependencyRepository(Database &database);

    QVector<TaskDependency> listActive() const;
    bool upsert(const TaskDependency &dependency);
    bool markDeleted(const QString &dependencyId, qint64 updatedAt);

private:
    Database &m_database;
};
