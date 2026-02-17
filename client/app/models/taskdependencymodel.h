#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include "db/repositories/taskdependencyrepository.h"

class TaskDependencyModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TaskIdRole,
        DependsOnTaskIdRole
    };

    explicit TaskDependencyModel(TaskDependencyRepository *repository, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void reload();
    Q_INVOKABLE void addDependency(const QString &taskId, const QString &dependsOnTaskId);
    Q_INVOKABLE void removeDependency(const QString &dependencyId);

signals:
    void dependencyCreated(const QString &dependencyId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);
    void dependencyDeleted(const QString &dependencyId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);

private:
    TaskDependencyRepository *m_repository;
    QVector<TaskDependency> m_dependencies;
};
