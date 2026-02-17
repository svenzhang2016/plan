#include "calendareventrepository.h"

#include <QSqlQuery>
#include <QVariant>

#include "db/database.h"

CalendarEventRepository::CalendarEventRepository(Database &database)
    : m_database(database)
{
}

QVector<CalendarEvent> CalendarEventRepository::listByDay(qint64 dayStartMs, qint64 dayEndMs) const
{
    QVector<CalendarEvent> events;
    QSqlQuery query(m_database.connection());
    query.prepare(
        "SELECT id, task_id, title, start_at, end_at, all_day, created_at, updated_at, deleted "
        "FROM calendar_event WHERE deleted = 0 AND start_at >= :start AND start_at < :end "
        "ORDER BY start_at ASC"
    );
    query.bindValue(":start", dayStartMs);
    query.bindValue(":end", dayEndMs);

    if (!query.exec()) {
        return events;
    }

    while (query.next()) {
        CalendarEvent event;
        event.id = query.value(0).toString();
        event.taskId = query.value(1).toString();
        event.title = query.value(2).toString();
        event.startAt = query.value(3).toLongLong();
        event.endAt = query.value(4).toLongLong();
        event.allDay = query.value(5).toInt();
        event.createdAt = query.value(6).toLongLong();
        event.updatedAt = query.value(7).toLongLong();
        event.deleted = query.value(8).toInt();
        events.push_back(event);
    }

    return events;
}

bool CalendarEventRepository::upsert(const CalendarEvent &event)
{
    QSqlQuery query(m_database.connection());
    query.prepare(
        "INSERT INTO calendar_event (id, task_id, title, start_at, end_at, all_day, created_at, updated_at, deleted) "
        "VALUES (:id, :task_id, :title, :start_at, :end_at, :all_day, :created_at, :updated_at, :deleted) "
        "ON CONFLICT(id) DO UPDATE SET "
        "task_id=excluded.task_id, title=excluded.title, start_at=excluded.start_at, end_at=excluded.end_at, "
        "all_day=excluded.all_day, created_at=excluded.created_at, updated_at=excluded.updated_at, deleted=excluded.deleted"
    );

    query.bindValue(":id", event.id);
    query.bindValue(":task_id", event.taskId);
    query.bindValue(":title", event.title);
    query.bindValue(":start_at", event.startAt);
    query.bindValue(":end_at", event.endAt);
    query.bindValue(":all_day", event.allDay);
    query.bindValue(":created_at", event.createdAt);
    query.bindValue(":updated_at", event.updatedAt);
    query.bindValue(":deleted", event.deleted);

    return query.exec();
}

bool CalendarEventRepository::markDeleted(const QString &eventId, qint64 updatedAt)
{
    QSqlQuery query(m_database.connection());
    query.prepare("UPDATE calendar_event SET deleted = 1, updated_at = :updated_at WHERE id = :id");
    query.bindValue(":updated_at", updatedAt);
    query.bindValue(":id", eventId);
    return query.exec();
}
