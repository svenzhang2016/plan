#include "taskmodel.h"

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
