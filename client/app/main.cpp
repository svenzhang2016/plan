#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSqlDatabase>
#include <QDebug>

#include "db/database.h"
#include "db/migrations.h"
#include "models/taskmodel.h"
#include "sync/syncmanager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    Database database;
    if (!database.open()) {
        qCritical() << "Database open failed:" << database.lastError();
        return 1;
    }

    Migrations migrations(database);
    if (!migrations.run()) {
        qCritical() << "Database migrations failed:" << database.lastError();
        return 1;
    }

    TaskRepository taskRepository(database);
    TaskModel taskModel(&taskRepository);
    SyncManager syncManager(database, &taskRepository);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [](const QList<QQmlError> &warnings) {
        for (const auto &warning : warnings) {
            qWarning().noquote() << warning.toString();
        }
    });
    engine.rootContext()->setContextProperty("taskModel", &taskModel);
    engine.rootContext()->setContextProperty("syncManager", &syncManager);

    const QUrl url(u"qrc:/Plan/app/qml/Main.qml"_qs);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
