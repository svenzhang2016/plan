#include "taskdependencymodel.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include <functional>

TaskDependencyModel::TaskDependencyModel(TaskDependencyRepository *repository, QObject *parent)
    : QAbstractListModel(parent)
    , m_repository(repository)
{
    reload();
}

int TaskDependencyModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_dependencies.size();
}

QVariant TaskDependencyModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_dependencies.size()) {
        return QVariant();
    }

    const TaskDependency &dep = m_dependencies.at(index.row());

    switch (role) {
    case IdRole:
        return dep.id;
    case TaskIdRole:
        return dep.taskId;
    case DependsOnTaskIdRole:
        return dep.dependsOnTaskId;
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> TaskDependencyModel::roleNames() const
{
    return {
        { IdRole, "id" },
        { TaskIdRole, "taskId" },
        { DependsOnTaskIdRole, "dependsOnTaskId" },
    };
}

void TaskDependencyModel::reload()
{
    if (!m_repository) {
        return;
    }

    beginResetModel();
    m_dependencies = m_repository->listActive();
    endResetModel();
}

void TaskDependencyModel::addDependency(const QString &taskId, const QString &dependsOnTaskId)
{
    if (!m_repository || taskId.isEmpty() || dependsOnTaskId.isEmpty()) {
        return;
    }

    if (!canAddDependency(taskId, dependsOnTaskId)) {
        emit dependencyError("Dependency creates a cycle");
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    TaskDependency dep;
    dep.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    dep.taskId = taskId;
    dep.dependsOnTaskId = dependsOnTaskId;
    dep.createdAt = now;
    dep.updatedAt = now;
    dep.deleted = 0;

    m_repository->upsert(dep);

    QJsonObject payload;
    payload["id"] = dep.id;
    payload["task_id"] = dep.taskId;
    payload["depends_on_task_id"] = dep.dependsOnTaskId;
    payload["created_at"] = static_cast<qint64>(dep.createdAt);
    payload["updated_at"] = static_cast<qint64>(dep.updatedAt);
    payload["deleted"] = dep.deleted;

    emit dependencyCreated(dep.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                           dep.updatedAt, now);
    reload();
}

void TaskDependencyModel::removeDependency(const QString &dependencyId)
{
    if (!m_repository || dependencyId.isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_repository->markDeleted(dependencyId, now);

    QJsonObject payload;
    payload["id"] = dependencyId;
    payload["deleted"] = 1;
    payload["updated_at"] = static_cast<qint64>(now);

    emit dependencyDeleted(dependencyId, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                           now, now);
    reload();
}

QVariantMap TaskDependencyModel::get(int index) const
{
    QVariantMap map;
    if (index < 0 || index >= m_dependencies.size()) {
        return map;
    }

    const auto &dep = m_dependencies.at(index);
    map["id"] = dep.id;
    map["taskId"] = dep.taskId;
    map["dependsOnTaskId"] = dep.dependsOnTaskId;
    return map;
}

bool TaskDependencyModel::canAddDependency(const QString &taskId, const QString &dependsOnTaskId) const
{
    if (taskId.isEmpty() || dependsOnTaskId.isEmpty() || taskId == dependsOnTaskId) {
        return false;
    }

    QHash<QString, QSet<QString>> graph;
    for (const auto &dep : m_dependencies) {
        if (dep.deleted == 0) {
            graph[dep.taskId].insert(dep.dependsOnTaskId);
        }
    }
    graph[taskId].insert(dependsOnTaskId);

    QSet<QString> visited;
    QSet<QString> stack;

    std::function<bool(const QString &)> dfs = [&](const QString &node) {
        if (stack.contains(node)) {
            return true;
        }
        if (visited.contains(node)) {
            return false;
        }
        visited.insert(node);
        stack.insert(node);
        for (const auto &next : graph.value(node)) {
            if (dfs(next)) {
                return true;
            }
        }
        stack.remove(node);
        return false;
    };

    for (auto it = graph.constBegin(); it != graph.constEnd(); ++it) {
        if (dfs(it.key())) {
            return false;
        }
    }

    return true;
}
