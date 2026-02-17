#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include "db/repositories/calendareventrepository.h"

class CalendarEventModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        StartAtRole,
        EndAtRole,
        AllDayRole
    };

    explicit CalendarEventModel(CalendarEventRepository *repository, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void loadDay(qint64 dayStartMs);
    Q_INVOKABLE void addEvent(const QString &title, qint64 startAt, qint64 endAt, bool allDay);
    Q_INVOKABLE void updateEvent(const QString &eventId, const QString &title, qint64 startAt, qint64 endAt, bool allDay);
    Q_INVOKABLE void deleteEvent(const QString &eventId);

signals:
    void eventCreated(const QString &eventId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);
    void eventUpdated(const QString &eventId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);
    void eventDeleted(const QString &eventId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt);

private:
    CalendarEventRepository *m_repository;
    QVector<CalendarEvent> m_events;
    qint64 m_dayStartMs = 0;
};
