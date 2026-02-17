#pragma once

#include "database.h"

class Migrations
{
public:
    explicit Migrations(Database &database);

    bool run();

private:
    Database &m_database;
};
