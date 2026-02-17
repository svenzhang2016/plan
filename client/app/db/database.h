#pragma once

#include <QSqlDatabase>
#include <QString>

class Database
{
public:
    Database();
    ~Database();

    bool open();
    QSqlDatabase connection() const;
    QString lastError() const;

private:
    QSqlDatabase m_db;
};
