#include "../../src/backends/userbackend.h"
#include "../fakes/fakeaccounts.h"
#include "../fakes/privatebus.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class UserBackendTest : public QObject
{
    Q_OBJECT
private slots:
    void readsUsersAndLoggedInState()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = QDBusConnection::connectToBus(privateBus.address(), "users-test");
        FakeAccounts accounts(bus);
        auto *alice = new FakeAccountUser;
        alice->userName = "alice";
        alice->uid = "1000";
        alice->fullName = "Alice Example";
        alice->iconFile = "/tmp/alice.png";
        accounts.addUser(alice);
        auto *system = new FakeAccountUser;
        system->userName = "system";
        system->uid = "999";
        system->systemAccount = true;
        accounts.addUser(system);
        QVERIFY(accounts.registerService());
        FakeLogined logined(bus);
        logined.userList = QStringLiteral("{\"LoggedInUsers\":[{\"Uid\":1000,\"Desktop\":\"wayland\"}]}");
        QVERIFY(logined.registerService());

        UserBackend users(bus);
        users.refresh();
        QCOMPARE(users.rowCount(), 1);
        const QModelIndex index = users.index(0, 0);
        QCOMPARE(users.data(index, UserBackend::NameRole).toString(), QStringLiteral("alice"));
        QCOMPARE(users.data(index, UserBackend::DisplayNameRole).toString(), QStringLiteral("Alice Example"));
        QCOMPARE(users.data(index, UserBackend::IconRole).toString(), QStringLiteral("/tmp/alice.png"));
        QVERIFY(users.data(index, UserBackend::LoggedInRole).toBool());
        QVERIFY(users.available());
        bus.disconnectFromBus("users-test");
    }

    void missingAccountsFallsBackToCurrentUser()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = QDBusConnection::connectToBus(privateBus.address(), "users-missing-test");
        UserBackend users(bus);
        users.refresh();
        QCOMPARE(users.rowCount(), 1);
        QVERIFY(!users.available());
        QCOMPARE(users.data(users.index(0, 0), UserBackend::NameRole).toString(),
                 users.currentUserName());
        bus.disconnectFromBus("users-missing-test");
    }
};

QTEST_GUILESS_MAIN(UserBackendTest)
#include "test_userbackend.moc"
