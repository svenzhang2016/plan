#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "db/database.h"
#include "db/migrations.h"
#include "models/taskmodel.h"
#include "sync/syncmanager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    Database database;
    if (!database.open()) {
        return 1;
    }

    Migrations migrations(database);
    if (!migrations.run()) {
        return 1;
    }

    TaskRepository taskRepository(database);
    TaskModel taskModel(&taskRepository);
    SyncManager syncManager(database, &taskRepository);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("taskModel", &taskModel);
    engine.rootContext()->setContextProperty("syncManager", &syncManager);

    const QUrl url(u"qrc:/Plan/Main.qml"_qs);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
