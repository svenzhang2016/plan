#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

struct CalendarEvent
{
    QString id;
    QString taskId;
    QString title;
    qint64 startAt = 0;
    qint64 endAt = 0;
    int allDay = 0;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
    int deleted = 0;
};

class Database;

class CalendarEventRepository
{
public:
    explicit CalendarEventRepository(Database &database);

    QVector<CalendarEvent> listByDay(qint64 dayStartMs, qint64 dayEndMs) const;
    bool upsert(const CalendarEvent &event);
    bool markDeleted(const QString &eventId, qint64 updatedAt);

private:
    Database &m_database;
};
