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
