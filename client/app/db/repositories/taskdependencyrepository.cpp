#include "taskdependencyrepository.h"

#include <QSqlQuery>
#include <QVariant>

#include "db/database.h"

TaskDependencyRepository::TaskDependencyRepository(Database &database)
    : m_database(database)
{
}

QVector<TaskDependency> TaskDependencyRepository::listActive() const
{
    QVector<TaskDependency> dependencies;
    QSqlQuery query(m_database.connection());
    query.prepare(
        "SELECT id, task_id, depends_on_task_id, created_at, updated_at, deleted "
        "FROM task_dependency WHERE deleted = 0 ORDER BY updated_at DESC"
    );

    if (!query.exec()) {
        return dependencies;
    }

    while (query.next()) {
        TaskDependency dep;
        dep.id = query.value(0).toString();
        dep.taskId = query.value(1).toString();
        dep.dependsOnTaskId = query.value(2).toString();
        dep.createdAt = query.value(3).toLongLong();
        dep.updatedAt = query.value(4).toLongLong();
        dep.deleted = query.value(5).toInt();
        dependencies.push_back(dep);
    }

    return dependencies;
}

bool TaskDependencyRepository::upsert(const TaskDependency &dependency)
{
    QSqlQuery query(m_database.connection());
    query.prepare(
        "INSERT INTO task_dependency (id, task_id, depends_on_task_id, created_at, updated_at, deleted) "
        "VALUES (:id, :task_id, :depends_on_task_id, :created_at, :updated_at, :deleted) "
        "ON CONFLICT(id) DO UPDATE SET "
        "task_id=excluded.task_id, depends_on_task_id=excluded.depends_on_task_id, "
        "created_at=excluded.created_at, updated_at=excluded.updated_at, deleted=excluded.deleted"
    );

    query.bindValue(":id", dependency.id);
    query.bindValue(":task_id", dependency.taskId);
    query.bindValue(":depends_on_task_id", dependency.dependsOnTaskId);
    query.bindValue(":created_at", dependency.createdAt);
    query.bindValue(":updated_at", dependency.updatedAt);
    query.bindValue(":deleted", dependency.deleted);

    return query.exec();
}

bool TaskDependencyRepository::markDeleted(const QString &dependencyId, qint64 updatedAt)
{
    QSqlQuery query(m_database.connection());
    query.prepare("UPDATE task_dependency SET deleted = 1, updated_at = :updated_at WHERE id = :id");
    query.bindValue(":updated_at", updatedAt);
    query.bindValue(":id", dependencyId);
    return query.exec();
}
