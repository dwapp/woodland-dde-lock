#include "../../src/backends/authbackend.h"
#include "../fakes/fakeauthenticate.h"
#include "../fakes/privatebus.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusUnixFileDescriptor>
#include <QSignalSpy>
#include <QtTest>
#include <unistd.h>

class AuthBackendTest : public QObject
{
    Q_OBJECT
private:
    QDBusConnection connectBus(const PrivateBus &privateBus, const QString &name)
    {
        return QDBusConnection::connectToBus(privateBus.address(), name);
    }

private slots:
    void createsOwnerBoundSessionAndStarts()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = connectBus(privateBus, QStringLiteral("auth-test"));
        QVERIFY(bus.isConnected());
        FakeAuthenticate fake(bus);
        QVERIFY(fake.registerService());

        AuthBackend backend(bus, QStringLiteral("alice"));
        QVERIFY2(backend.createSession(), "Authenticate1 session was not created");
        QCOMPARE(fake.lastUser, QStringLiteral("alice"));
        QCOMPARE(fake.lastFlags, 1);
        QCOMPARE(fake.lastAppType, 2);
        QCOMPARE(backend.sessionPath(), QStringLiteral("/org/deepin/dde/Authenticate1/Session/1"));
        QCOMPARE(backend.sessionService(), fake.ownerName);
        QVERIFY(backend.start(AuthType::Password));
        QCOMPARE(fake.session->startFlags, 1);
        QCOMPARE(fake.session->startTimeout, -1);
        bus.disconnectFromBus(QStringLiteral("auth-test"));
    }

    void submitsPasswordThroughFd()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = connectBus(privateBus, QStringLiteral("token-test"));
        FakeAuthenticate fake(bus);
        QVERIFY(fake.registerService());
        AuthBackend backend(bus, QStringLiteral("alice"));
        QVERIFY(backend.createSession());
        QVERIFY(backend.start(AuthType::Password));
        backend.submitPassword(QStringLiteral("correct"));
        QTRY_COMPARE(fake.session->tokenSize, 7);
        QCOMPARE(fake.session->tokenFlags, int(AuthType::Password));
        QCOMPARE(fake.session->token, QByteArray("correct"));
        bus.disconnectFromBus(QStringLiteral("token-test"));
    }

    void handlesSingleAndMultiFactorSuccess()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = connectBus(privateBus, QStringLiteral("status-test"));
        FakeAuthenticate fake(bus);
        QVERIFY(fake.registerService());
        AuthBackend backend(bus, QStringLiteral("alice"));
        QVERIFY(backend.createSession());
        QSignalSpy unlocks(&backend, &AuthBackend::unlockRequested);
        fake.emitStatus(int(AuthType::Password), int(AuthState::Failure),
                                  QStringLiteral("Wrong password"));
        QTRY_COMPARE(backend.statusText(), QStringLiteral("Wrong password"));
        QCOMPARE(unlocks.size(), 0);
        fake.emitStatus(int(AuthType::Password), int(AuthState::Success), QString());
        QTRY_COMPARE(unlocks.size(), 1);
        fake.emitStatus(int(AuthType::Password), int(AuthState::Success), QString());
        QTRY_COMPARE(unlocks.size(), 1);
        bus.disconnectFromBus(QStringLiteral("status-test"));
    }

    void waitsForFinalMfaResult()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = connectBus(privateBus, QStringLiteral("mfa-test"));
        FakeAuthenticate fake(bus);
        fake.session->setMfa(true);
        QVERIFY(fake.registerService());
        AuthBackend backend(bus, QStringLiteral("alice"));
        QVERIFY(backend.createSession());
        QSignalSpy unlocks(&backend, &AuthBackend::unlockRequested);
        fake.emitStatus(int(AuthType::Password), int(AuthState::Success), QString());
        QCoreApplication::processEvents();
        QCOMPARE(unlocks.size(), 0);
        fake.emitStatus(int(AuthType::All), int(AuthState::Success), QString());
        QTRY_COMPARE(unlocks.size(), 1);
        bus.disconnectFromBus(QStringLiteral("mfa-test"));
    }

    void cancellationIgnoresLateSuccess()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = connectBus(privateBus, QStringLiteral("cancel-test"));
        FakeAuthenticate fake(bus);
        QVERIFY(fake.registerService());
        AuthBackend backend(bus, QStringLiteral("alice"));
        QVERIFY(backend.createSession());
        backend.cancel();
        QSignalSpy unlocks(&backend, &AuthBackend::unlockRequested);
        fake.emitStatus(int(AuthType::Password), int(AuthState::Success), QString());
        QCoreApplication::processEvents();
        QCOMPARE(unlocks.size(), 0);
        bus.disconnectFromBus(QStringLiteral("cancel-test"));
    }

    void reportsMissingAuthenticationService()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = connectBus(privateBus, QStringLiteral("missing-auth-test"));
        AuthBackend backend(bus, QStringLiteral("alice"));
        QSignalSpy unavailable(&backend, &AuthBackend::unavailableChanged);
        QVERIFY(!backend.createSession());
        QVERIFY(backend.unavailable());
        QCOMPARE(unavailable.size(), 1);
        bus.disconnectFromBus(QStringLiteral("missing-auth-test"));
    }
};

QTEST_GUILESS_MAIN(AuthBackendTest)
#include "test_authbackend.moc"
