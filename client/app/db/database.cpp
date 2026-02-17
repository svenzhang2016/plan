#include "database.h"

#include <QDir>
#include <QSqlError>

Database::Database()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    const QString dataPath = QDir::homePath() + "/.plan";
    QDir().mkpath(dataPath);
    m_db.setDatabaseName(dataPath + "/plan.db");
}

Database::~Database()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool Database::open()
{
    return m_db.open();
}

QSqlDatabase Database::connection() const
{
    return m_db;
}

QString Database::lastError() const
{
    return m_db.lastError().text();
}
