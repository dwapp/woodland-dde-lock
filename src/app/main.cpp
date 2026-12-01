#include "lockcontroller.h"
#include "options.h"
#include "screencontroller.h"
#include "../backends/powerbackend.h"
#include "../backends/userbackend.h"
#include "../backends/wallpaperbackend.h"

#include <QDBusConnection>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <qqml.h>
#include <QQmlContext>
#include <QTextStream>
#include <QTimer>

#include "qwaylandextsessionlockmanagerintegration.h"

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    const Options options = parseOptions(argc, argv);
    if (!options.valid) {
        QTextStream(stderr) << options.error;
        return 2;
    }
    if (options.showHelp) {
        QTextStream(stdout) << optionsHelp();
        return 0;
    }

    QQmlApplicationEngine engine;
    auto systemBus = QDBusConnection::systemBus();
    auto sessionBus = QDBusConnection::sessionBus();
    UserBackend users(systemBus);
    users.refresh();
    AuthBackend auth(systemBus, users.currentUserName());
    PowerBackend power(sessionBus);
    power.refresh();
    WallpaperBackend wallpaper(systemBus, options.noWallpaper, &users);
    wallpaper.reload();
    ScreenController screens;

    LockController *controller = nullptr;
    controller = new LockController(&auth,
        [&engine](bool locked) {
            const auto roots = engine.rootObjects();
            if (!roots.isEmpty()) {
                roots.constFirst()->setProperty("locked", locked);
            }
        },
        [&app](int code) { app.exit(code); }, &app);
    QObject::connect(controller, &LockController::diagnostic, &app,
                     [](const QString &line) { QTextStream(stdout) << line << Qt::endl; });
    if (options.smokeAutoUnlockMs > 0) {
        QObject::connect(controller, &LockController::lockEstablished, controller,
                         [controller, ms = options.smokeAutoUnlockMs] {
            QTimer::singleShot(ms, controller, &LockController::unlockForSmoke);
        });
    }

    qmlRegisterSingletonInstance("WoodlandDdeLock", 1, 0, "AuthBackend", &auth);
    qmlRegisterSingletonInstance("WoodlandDdeLock", 1, 0, "PowerBackend", &power);
    qmlRegisterSingletonInstance("WoodlandDdeLock", 1, 0, "UserBackend", &users);
    qmlRegisterSingletonInstance("WoodlandDdeLock", 1, 0, "WallpaperBackend", &wallpaper);
    qmlRegisterSingletonInstance("WoodlandDdeLock", 1, 0, "ScreenController", &screens);
    engine.loadFromModule("WoodlandDdeLock", "Main");
    if (engine.rootObjects().isEmpty()) {
        QTextStream(stderr) << "Unable to load the lock screen UI.\n";
        return 1;
    }
    if (auto *manager = ExtSessionLockV1Qt::QWaylandExtSessionLockManagerIntegration::instance()) {
        QObject::connect(manager,
                         &ExtSessionLockV1Qt::QWaylandExtSessionLockManagerIntegration::protocolLocked,
                         controller, &LockController::protocolLocked);
        QObject::connect(
          manager,
          &ExtSessionLockV1Qt::QWaylandExtSessionLockManagerIntegration::protocolFinished,
          controller, &LockController::protocolFinished);
    }
    auth.createSession();
    auth.start(AuthType::Password);
    return app.exec();
}
