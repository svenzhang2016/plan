#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSqlDatabase>
#include <QDebug>
#include <QJsonDocument>

#include "db/database.h"
#include "db/migrations.h"
#include "db/repositories/changelogrepository.h"
#include "db/repositories/calendareventrepository.h"
#include "db/repositories/taskdependencyrepository.h"
#include "models/taskmodel.h"
#include "models/calendareventmodel.h"
#include "models/taskdependencymodel.h"
#include "models/settingsdialogmodel.h"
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
    ChangeLogRepository changeLogRepository(database);
    CalendarEventRepository eventRepository(database);
    CalendarEventModel calendarEventModel(&eventRepository);
    TaskDependencyRepository dependencyRepository(database);
    TaskDependencyModel dependencyModel(&dependencyRepository);

    TaskModel taskModel(&taskRepository);
    SettingsModel settingsModel(database, &changeLogRepository);
    SyncManager syncManager(database, &taskRepository, &eventRepository, &dependencyRepository, &changeLogRepository);

    QObject::connect(&taskModel, &TaskModel::taskCreated, &syncManager,
                     [&syncManager](const QString &taskId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("task", taskId, "insert", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&taskModel, &TaskModel::taskDeleted, &syncManager,
                     [&syncManager](const QString &taskId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("task", taskId, "delete", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&taskModel, &TaskModel::taskUpdated, &syncManager,
                     [&syncManager](const QString &taskId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("task", taskId, "update", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&calendarEventModel, &CalendarEventModel::eventCreated, &syncManager,
                     [&syncManager](const QString &eventId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("calendar_event", eventId, "insert", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&calendarEventModel, &CalendarEventModel::eventUpdated, &syncManager,
                     [&syncManager](const QString &eventId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("calendar_event", eventId, "update", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&calendarEventModel, &CalendarEventModel::eventDeleted, &syncManager,
                     [&syncManager](const QString &eventId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("calendar_event", eventId, "delete", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&dependencyModel, &TaskDependencyModel::dependencyCreated, &syncManager,
                     [&syncManager](const QString &dependencyId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("task_dependency", dependencyId, "insert", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QObject::connect(&dependencyModel, &TaskDependencyModel::dependencyDeleted, &syncManager,
                     [&syncManager](const QString &dependencyId, const QString &payloadJson, qint64 updatedAt, qint64 clientUpdatedAt) {
                         QJsonDocument doc = QJsonDocument::fromJson(payloadJson.toUtf8());
                         syncManager.appendChangeLog("task_dependency", dependencyId, "delete", doc.object(), updatedAt, clientUpdatedAt);
                     });

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [](const QList<QQmlError> &warnings) {
        for (const auto &warning : warnings) {
            qWarning().noquote() << warning.toString();
        }
    });
    engine.rootContext()->setContextProperty("taskModel", &taskModel);
    engine.rootContext()->setContextProperty("calendarEventModel", &calendarEventModel);
    engine.rootContext()->setContextProperty("dependencyModel", &dependencyModel);
    engine.rootContext()->setContextProperty("syncManager", &syncManager);
    engine.rootContext()->setContextProperty("settingsModel", &settingsModel);

    const QUrl url(u"qrc:/Plan/app/qml/Main.qml"_qs);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
