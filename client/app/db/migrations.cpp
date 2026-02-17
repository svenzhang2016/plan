#include "migrations.h"

#include <QSqlQuery>
#include <QSqlError>

Migrations::Migrations(Database &database)
    : m_database(database)
{
}

bool Migrations::run()
{
    QSqlQuery query(m_database.connection());

    const char *statements[] = {
        "CREATE TABLE IF NOT EXISTS task ("
        "id TEXT PRIMARY KEY,"
        "title TEXT NOT NULL,"
        "description TEXT,"
        "status TEXT NOT NULL,"
        "priority INTEGER NOT NULL DEFAULT 0,"
        "start_at INTEGER,"
        "due_at INTEGER,"
        "estimate_minutes INTEGER,"
        "actual_minutes INTEGER,"
        "progress INTEGER NOT NULL DEFAULT 0,"
        "created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "deleted INTEGER NOT NULL DEFAULT 0"
        ");",
        "CREATE TABLE IF NOT EXISTS task_dependency ("
        "id TEXT PRIMARY KEY,"
        "task_id TEXT NOT NULL,"
        "depends_on_task_id TEXT NOT NULL,"
        "created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "deleted INTEGER NOT NULL DEFAULT 0"
        ");",
        "CREATE TABLE IF NOT EXISTS calendar_event ("
        "id TEXT PRIMARY KEY,"
        "task_id TEXT,"
        "title TEXT NOT NULL,"
        "start_at INTEGER NOT NULL,"
        "end_at INTEGER NOT NULL,"
        "all_day INTEGER NOT NULL DEFAULT 0,"
        "created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "deleted INTEGER NOT NULL DEFAULT 0"
        ");",
        "CREATE TABLE IF NOT EXISTS reminder ("
        "id TEXT PRIMARY KEY,"
        "target_type TEXT NOT NULL,"
        "target_id TEXT NOT NULL,"
        "remind_at INTEGER NOT NULL,"
        "fired INTEGER NOT NULL DEFAULT 0,"
        "created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "deleted INTEGER NOT NULL DEFAULT 0"
        ");",
        "CREATE TABLE IF NOT EXISTS tag ("
        "id TEXT PRIMARY KEY,"
        "name TEXT NOT NULL UNIQUE,"
        "color TEXT,"
        "created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "deleted INTEGER NOT NULL DEFAULT 0"
        ");",
        "CREATE TABLE IF NOT EXISTS task_tag ("
        "task_id TEXT NOT NULL,"
        "tag_id TEXT NOT NULL,"
        "created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "deleted INTEGER NOT NULL DEFAULT 0,"
        "PRIMARY KEY (task_id, tag_id)"
        ");",
        "CREATE TABLE IF NOT EXISTS change_log ("
        "id TEXT PRIMARY KEY,"
        "entity TEXT NOT NULL,"
        "entity_id TEXT NOT NULL,"
        "op TEXT NOT NULL,"
        "payload_json TEXT NOT NULL,"
        "updated_at INTEGER NOT NULL,"
        "client_updated_at INTEGER NOT NULL,"
        "device_id TEXT NOT NULL,"
        "pushed INTEGER NOT NULL DEFAULT 0"
        ");",
        "CREATE TABLE IF NOT EXISTS sync_state ("
        "key TEXT PRIMARY KEY,"
        "value TEXT NOT NULL"
        ");",
        "CREATE INDEX IF NOT EXISTS idx_task_updated_at ON task(updated_at);",
        "CREATE INDEX IF NOT EXISTS idx_change_log_updated_at ON change_log(updated_at);",
    };

    for (const char *statement : statements) {
        if (!query.exec(statement)) {
            return false;
        }
    }

    query.exec("ALTER TABLE change_log ADD COLUMN client_updated_at INTEGER");
    query.exec("ALTER TABLE change_log ADD COLUMN pushed INTEGER NOT NULL DEFAULT 0");

    return true;
}
