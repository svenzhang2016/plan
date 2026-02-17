#pragma once

#include <QAbstractListModel>
#include <QObject>
#include <QString>
#include <QVector>
#include <QtGlobal>
#include <QByteArray>
#include <QHash>
#include <QVariant>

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
        StartAtRole,
        DueAtRole,
        UpdatedAtRole
    };

    explicit TaskModel(TaskRepository *repository, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void reload();
    Q_INVOKABLE void addTask(const QString &title);
    Q_INVOKABLE void deleteTask(const QString &taskId);
    Q_INVOKABLE void updateTaskDates(const QString &taskId, qint64 startAt, qint64 dueAt);
    Q_INVOKABLE void updateTaskProgress(const QString &taskId, int progress);
    Q_INVOKABLE int indexOfId(const QString &taskId) const;
    Q_INVOKABLE QVariantMap taskById(const QString &taskId) const;

signals:
    void taskCreated(const QString &taskId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);
    void taskDeleted(const QString &taskId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);
    void taskUpdated(const QString &taskId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);

private:
    TaskRepository *m_repository;
    QVector<Task> m_tasks;
};
