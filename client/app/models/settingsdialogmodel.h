#pragma once

#include <QObject>
#include <QString>

class Database;
class ChangeLogRepository;

class SettingsModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(bool statusOk READ statusOk NOTIFY statusChanged)

public:
    SettingsModel(Database &database, ChangeLogRepository *changeLogRepository, QObject *parent = nullptr);

    QString statusMessage() const;
    bool statusOk() const;

    Q_INVOKABLE void saveCredentials(const QString &serverUrl, const QString &deviceId, const QString &pairingToken);
    Q_INVOKABLE void pairDevice(const QString &serverUrl);
    Q_INVOKABLE void loadCredentials();

signals:
    void statusChanged();
    void credentialsPaired(const QString &serverUrl, const QString &deviceId, const QString &pairingToken);

private:
    void setStatus(bool ok, const QString &message);

    Database &m_database;
    ChangeLogRepository *m_changeLogRepository;
    QString m_statusMessage;
    bool m_statusOk = true;
};
