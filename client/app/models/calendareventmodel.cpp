#include "calendareventmodel.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

CalendarEventModel::CalendarEventModel(CalendarEventRepository *repository, QObject *parent)
    : QAbstractListModel(parent)
    , m_repository(repository)
{
}

int CalendarEventModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_events.size();
}

QVariant CalendarEventModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_events.size()) {
        return QVariant();
    }

    const CalendarEvent &event = m_events.at(index.row());

    switch (role) {
    case IdRole:
        return event.id;
    case TitleRole:
        return event.title;
    case StartAtRole:
        return static_cast<qint64>(event.startAt);
    case EndAtRole:
        return static_cast<qint64>(event.endAt);
    case AllDayRole:
        return event.allDay;
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> CalendarEventModel::roleNames() const
{
    return {
        { IdRole, "id" },
        { TitleRole, "title" },
        { StartAtRole, "startAt" },
        { EndAtRole, "endAt" },
        { AllDayRole, "allDay" },
    };
}

void CalendarEventModel::loadDay(qint64 dayStartMs)
{
    if (!m_repository) {
        return;
    }

    m_dayStartMs = dayStartMs;
    const qint64 dayEndMs = dayStartMs + 24 * 60 * 60 * 1000;
    beginResetModel();
    m_events = m_repository->listByDay(dayStartMs, dayEndMs);
    endResetModel();
}

void CalendarEventModel::addEvent(const QString &title, qint64 startAt, qint64 endAt, bool allDay)
{
    if (!m_repository || title.trimmed().isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    CalendarEvent event;
    event.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    event.taskId = "";
    event.title = title.trimmed();
    event.startAt = startAt;
    event.endAt = endAt;
    event.allDay = allDay ? 1 : 0;
    event.createdAt = now;
    event.updatedAt = now;
    event.deleted = 0;

    m_repository->upsert(event);

    QJsonObject payload;
    payload["id"] = event.id;
    payload["task_id"] = event.taskId;
    payload["title"] = event.title;
    payload["start_at"] = static_cast<qint64>(event.startAt);
    payload["end_at"] = static_cast<qint64>(event.endAt);
    payload["all_day"] = event.allDay;
    payload["created_at"] = static_cast<qint64>(event.createdAt);
    payload["updated_at"] = static_cast<qint64>(event.updatedAt);
    payload["deleted"] = event.deleted;

    emit eventCreated(event.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                      event.updatedAt, now);

    if (m_dayStartMs > 0) {
        loadDay(m_dayStartMs);
    }
}

void CalendarEventModel::updateEvent(const QString &eventId, const QString &title, qint64 startAt, qint64 endAt, bool allDay)
{
    if (!m_repository || eventId.isEmpty() || title.trimmed().isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    CalendarEvent event;
    event.id = eventId;
    event.title = title.trimmed();
    event.startAt = startAt;
    event.endAt = endAt;
    event.allDay = allDay ? 1 : 0;
    event.createdAt = now;
    event.updatedAt = now;
    event.deleted = 0;

    m_repository->upsert(event);

    QJsonObject payload;
    payload["id"] = event.id;
    payload["task_id"] = event.taskId;
    payload["title"] = event.title;
    payload["start_at"] = static_cast<qint64>(event.startAt);
    payload["end_at"] = static_cast<qint64>(event.endAt);
    payload["all_day"] = event.allDay;
    payload["created_at"] = static_cast<qint64>(event.createdAt);
    payload["updated_at"] = static_cast<qint64>(event.updatedAt);
    payload["deleted"] = event.deleted;

    emit eventUpdated(event.id, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                      event.updatedAt, now);

    if (m_dayStartMs > 0) {
        loadDay(m_dayStartMs);
    }
}

void CalendarEventModel::deleteEvent(const QString &eventId)
{
    if (!m_repository || eventId.isEmpty()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_repository->markDeleted(eventId, now);

    QJsonObject payload;
    payload["id"] = eventId;
    payload["deleted"] = 1;
    payload["updated_at"] = static_cast<qint64>(now);

    emit eventDeleted(eventId, QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)),
                      now, now);

    if (m_dayStartMs > 0) {
        loadDay(m_dayStartMs);
    }
}
