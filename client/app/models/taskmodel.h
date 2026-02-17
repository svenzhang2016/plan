#pragma once

#include <QAbstractListModel>
#include <QObject>
#include <QVector>

#include "db/repositories/taskrepository.h"

class TaskModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        StatusRole,
        PriorityRole,
        ProgressRole,
        UpdatedAtRole
    };

    explicit TaskModel(TaskRepository *repository, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void reload();
    Q_INVOKABLE void addTask(const QString &title);
    Q_INVOKABLE void deleteTask(const QString &taskId);

private:
    TaskRepository *m_repository;
    QVector<Task> m_tasks;
};
