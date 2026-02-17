#pragma once

#include <QObject>
#include <QNetworkAccessManager>

#include "db/database.h"
#include "db/repositories/taskrepository.h"

class SyncManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serverUrl READ serverUrl WRITE setServerUrl NOTIFY serverUrlChanged)
    Q_PROPERTY(QString deviceId READ deviceId WRITE setDeviceId NOTIFY deviceIdChanged)
    Q_PROPERTY(QString pairingToken READ pairingToken WRITE setPairingToken NOTIFY pairingTokenChanged)

public:
    explicit SyncManager(Database &database, TaskRepository *taskRepository, QObject *parent = nullptr);

    QString serverUrl() const;
    void setServerUrl(const QString &url);

    QString deviceId() const;
    void setDeviceId(const QString &deviceId);

    QString pairingToken() const;
    void setPairingToken(const QString &token);

    Q_INVOKABLE void pull();
    Q_INVOKABLE void push();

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
    QNetworkAccessManager m_network;
    QString m_serverUrl = "http://localhost:3000";
    QString m_deviceId;
    QString m_pairingToken;
};
