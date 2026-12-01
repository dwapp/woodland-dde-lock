#include "../../src/backends/wallpaperbackend.h"
#include "../fakes/fakeaccounts.h"
#include "../fakes/privatebus.h"

#include <QtTest>
#include <pwd.h>
#include <unistd.h>

class WallpaperBackendTest : public QObject
{
    Q_OBJECT
private:
    void setup(PrivateBus &privateBus, QDBusConnection &bus,
               FakeAccountUser *&alice)
    {
        QVERIFY(privateBus.start());
        bus = QDBusConnection::connectToBus(privateBus.address(), "wallpaper-test");
        auto *user = new FakeAccountUser;
        user->userName = QString::fromLocal8Bit(getpwuid(getuid())->pw_name);
        user->uid = QString::number(getuid());
        user->backgrounds = {QStringLiteral("/tmp/a.png")};
        user->greeterBackground = QStringLiteral("/tmp/greeter.png");
        alice = user;
    }

private slots:
    void transparentModeSkipsWallpaperReads()
    {
        PrivateBus privateBus;
        QDBusConnection bus(QStringLiteral("wallpaper-unconnected"));
        FakeAccountUser *alice = nullptr;
        setup(privateBus, bus, alice);
        FakeAccounts accounts(bus);
        accounts.addUser(alice);
        QVERIFY(accounts.registerService());
        UserBackend users(bus);
        users.refresh();
        WallpaperBackend wallpaper(bus, true, &users);
        wallpaper.reload();
        QCOMPARE(wallpaper.source(), QUrl());
        QVERIFY(wallpaper.transparent());
        QCOMPARE(alice->propertyReads, 0);
        bus.disconnectFromBus("wallpaper-test");
    }

    void desktopWallpaperHasPriority()
    {
        PrivateBus privateBus;
        QDBusConnection bus(QStringLiteral("wallpaper-unconnected"));
        FakeAccountUser *alice = nullptr;
        setup(privateBus, bus, alice);
        FakeAccounts accounts(bus);
        accounts.addUser(alice);
        QVERIFY(accounts.registerService());
        UserBackend users(bus);
        users.refresh();
        WallpaperBackend wallpaper(bus, false, &users);
        wallpaper.reload();
        QCOMPARE(wallpaper.source(), QUrl::fromLocalFile("/tmp/a.png"));
        QVERIFY(!wallpaper.transparent());
        alice->backgrounds.clear();
        wallpaper.reload();
        QCOMPARE(wallpaper.source(), QUrl::fromLocalFile("/tmp/greeter.png"));
        alice->greeterBackground.clear();
        wallpaper.reload();
        QVERIFY(wallpaper.source().isEmpty());
        QVERIFY(!wallpaper.transparent());
        bus.disconnectFromBus("wallpaper-test");
    }
};

QTEST_GUILESS_MAIN(WallpaperBackendTest)
#include "test_wallpaperbackend.moc"
