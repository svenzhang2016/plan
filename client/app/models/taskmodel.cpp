#include "taskmodel.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

TaskModel::TaskModel(TaskRepository *repository, QObject *parent)
    : QAbstractListModel(parent)
    , m_repository(repository)
{
    reload();
}

int TaskModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_tasks.size();
}

QVariant TaskModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tasks.size()) {
        return QVariant();
    }

    const Task &task = m_tasks.at(index.row());

    switch (role) {
    case IdRole:
        return task.id;
    case TitleRole:
        return task.title;
    case StatusRole:
        return task.status;
    case PriorityRole:
        return task.priority;
    case ProgressRole:
        return task.progress;
    case StartAtRole:
        return static_cast<qint64>(task.startAt);
    case DueAtRole:
        return static_cast<qint64>(task.dueAt);
    case UpdatedAtRole:
        return static_cast<qint64>(task.updatedAt);
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> TaskModel::roleNames() const
{
    return {
        { IdRole, "id" },
        { TitleRole, "title" },
        { StatusRole, "status" },
        { PriorityRole, "priority" },
        { ProgressRole, "progress" },
        { StartAtRole, "startAt" },
        { DueAtRole, "dueAt" },
        { UpdatedAtRole, "updatedAt" },
    };
}

void TaskModel::reload()
{
    if (!m_repository) {
        return;
    }

    beginResetModel();
    m_tasks = m_repository->listActive();
    endResetModel();
}

void TaskModel::addTask(const QString &title)
{
    if (!m_repository || title.trimmed().isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    Task task;
    task.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    task.title = title.trimmed();
    task.description = "";
    task.status = "todo";
    task.priority = 0;
    task.progress = 0;
    task.startAt = now;
    task.dueAt = now + 24 * 60 * 60 * 1000;
    task.createdAt = now;
    task.updatedAt = now;
    task.deleted = 0;

    m_repository->upsert(task);

    QJsonObject payload;
    payload["id"] = task.id;
    payload["title"] = task.title;
    payload["description"] = task.description;
    payload["status"] = task.status;
    payload["priority"] = task.priority;
    payload["progress"] = task.progress;
    payload["start_at"] = static_cast<qint64>(task.startAt);
    payload["due_at"] = static_cast<qint64>(task.dueAt);
    payload["created_at"] = static_cast<qint64>(task.createdAt);
    payload["updated_at"] = static_cast<qint64>(task.updatedAt);
    payload["deleted"] = task.deleted;

    emit taskCreated(task.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                     task.updatedAt, now);

    reload();
}

void TaskModel::deleteTask(const QString &taskId)
{
    if (!m_repository || taskId.isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    auto existing = m_repository->getById(taskId);
    if (!existing.has_value()) {
        return;
    }

    Task task = existing.value();
    task.deleted = 1;
    task.updatedAt = now;
    m_repository->markDeleted(taskId, now);

    QJsonObject payload;
    payload["id"] = task.id;
    payload["title"] = task.title;
    payload["description"] = task.description;
    payload["status"] = task.status;
    payload["priority"] = task.priority;
    payload["progress"] = task.progress;
    payload["created_at"] = static_cast<qint64>(task.createdAt);
    payload["updated_at"] = static_cast<qint64>(task.updatedAt);
    payload["deleted"] = task.deleted;

    emit taskDeleted(task.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                     task.updatedAt, now);

    reload();
}

void TaskModel::updateTaskDates(const QString &taskId, qint64 startAt, qint64 dueAt)
{
    if (!m_repository || taskId.isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    auto existing = m_repository->getById(taskId);
    if (!existing.has_value()) {
        return;
    }

    Task task = existing.value();
    task.startAt = startAt == 0 ? now : startAt;
    task.dueAt = dueAt == 0 ? task.startAt + 24 * 60 * 60 * 1000 : dueAt;
    task.updatedAt = now;

    m_repository->upsert(task);

    QJsonObject payload;
    payload["id"] = task.id;
    payload["title"] = task.title;
    payload["description"] = task.description;
    payload["status"] = task.status;
    payload["priority"] = task.priority;
    payload["start_at"] = static_cast<qint64>(task.startAt);
    payload["due_at"] = static_cast<qint64>(task.dueAt);
    payload["estimate_minutes"] = task.estimateMinutes;
    payload["actual_minutes"] = task.actualMinutes;
    payload["progress"] = task.progress;
    payload["created_at"] = static_cast<qint64>(task.createdAt);
    payload["updated_at"] = static_cast<qint64>(task.updatedAt);
    payload["deleted"] = task.deleted;

    emit taskUpdated(task.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                     task.updatedAt, now);

    reload();
}

void TaskModel::updateTaskProgress(const QString &taskId, int progress)
{
    if (!m_repository || taskId.isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    auto existing = m_repository->getById(taskId);
    if (!existing.has_value()) {
        return;
    }

    Task task = existing.value();
    task.progress = qBound(0, progress, 100);
    task.updatedAt = now;
    if (task.startAt == 0) {
        task.startAt = now;
    }
    if (task.dueAt == 0) {
        task.dueAt = task.startAt + 24 * 60 * 60 * 1000;
    }

    m_repository->upsert(task);

    QJsonObject payload;
    payload["id"] = task.id;
    payload["title"] = task.title;
    payload["description"] = task.description;
    payload["status"] = task.status;
    payload["priority"] = task.priority;
    payload["start_at"] = static_cast<qint64>(task.startAt);
    payload["due_at"] = static_cast<qint64>(task.dueAt);
    payload["estimate_minutes"] = task.estimateMinutes;
    payload["actual_minutes"] = task.actualMinutes;
    payload["progress"] = task.progress;
    payload["created_at"] = static_cast<qint64>(task.createdAt);
    payload["updated_at"] = static_cast<qint64>(task.updatedAt);
    payload["deleted"] = task.deleted;

    emit taskUpdated(task.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                     task.updatedAt, now);

    reload();
}

int TaskModel::indexOfId(const QString &taskId) const
{
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks.at(i).id == taskId) {
            return i;
        }
    }
    return -1;
}

QVariantMap TaskModel::taskById(const QString &taskId) const
{
    QVariantMap map;
    for (const auto &task : m_tasks) {
        if (task.id == taskId) {
            map["id"] = task.id;
            map["title"] = task.title;
            map["status"] = task.status;
            map["priority"] = task.priority;
            map["progress"] = task.progress;
            map["startAt"] = static_cast<qint64>(task.startAt);
            map["dueAt"] = static_cast<qint64>(task.dueAt);
            map["updatedAt"] = static_cast<qint64>(task.updatedAt);
            break;
        }
    }
    return map;
}
