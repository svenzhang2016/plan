#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QtGlobal>

#include "db/database.h"
#include "db/repositories/changelogrepository.h"
#include "db/repositories/taskrepository.h"
#include "db/repositories/calendareventrepository.h"
#include "db/repositories/taskdependencyrepository.h"

class SyncManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serverUrl READ serverUrl WRITE setServerUrl NOTIFY serverUrlChanged)
    Q_PROPERTY(QString deviceId READ deviceId WRITE setDeviceId NOTIFY deviceIdChanged)
    Q_PROPERTY(QString pairingToken READ pairingToken WRITE setPairingToken NOTIFY pairingTokenChanged)

public:
    explicit SyncManager(Database &database, TaskRepository *taskRepository,
                         CalendarEventRepository *calendarEventRepository,
                         TaskDependencyRepository *taskDependencyRepository,
                         ChangeLogRepository *changeLogRepository,
                         QObject *parent = nullptr);

    QString serverUrl() const;
    void setServerUrl(const QString &url);

    QString deviceId() const;
    void setDeviceId(const QString &deviceId);

    QString pairingToken() const;
    void setPairingToken(const QString &token);

    Q_INVOKABLE void pull();
    Q_INVOKABLE void push();
    Q_INVOKABLE void setCredentials(const QString &serverUrl, const QString &deviceId, const QString &pairingToken);

    bool appendChangeLog(const QString &entity, const QString &entityId, const QString &op,
                         const QJsonObject &payload, qint64 updatedAt, qint64 clientUpdatedAt);

signals:
    void serverUrlChanged();
    void deviceIdChanged();
    void pairingTokenChanged();
    void syncFinished(bool ok, const QString &message);

private:
    void applyChange(const QJsonObject &change);
    qint64 getLastServerTime() const;
    void setLastServerTime(qint64 value);

    Database &m_database;
    TaskRepository *m_taskRepository;
    CalendarEventRepository *m_calendarEventRepository;
    TaskDependencyRepository *m_taskDependencyRepository;
    QNetworkAccessManager m_network;
    QString m_serverUrl = "http://localhost:3000";
    QString m_deviceId;
    QString m_pairingToken;
    ChangeLogRepository *m_changeLogRepository = nullptr;
};
