#include "../../src/backends/powerbackend.h"
#include "../fakes/fakesessionmanager.h"
#include "../fakes/privatebus.h"

#include <QtTest>

class PowerBackendTest : public QObject
{
    Q_OBJECT
private slots:
    void queriesCapabilitiesAndMapsActions()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = QDBusConnection::connectToBus(privateBus.address(), "power-test");
        FakeSessionManager fake(bus);
        QVERIFY(fake.registerService());
        PowerBackend power(bus);
        QVERIFY(power.refresh());
        QVERIFY(power.available());
        QVERIFY(power.canShutdown());
        QVERIFY(!power.canReboot());
        QVERIFY(power.canSuspend());
        QVERIFY(power.canHibernate());
        QVERIFY(power.canLogout());
        power.request(PowerBackend::Shutdown);
        QTRY_COMPARE(fake.calls.size(), 1);
        QCOMPARE(fake.calls.last().method, QStringLiteral("RequestShutdown"));
        power.request(PowerBackend::Reboot);
        QCoreApplication::processEvents();
        QCOMPARE(fake.calls.size(), 1);
        power.request(PowerBackend::Suspend);
        power.request(PowerBackend::Hibernate);
        power.request(PowerBackend::Logout);
        QTRY_COMPARE(fake.calls.size(), 4);
        QCOMPARE(fake.calls.at(1).method, QStringLiteral("RequestSuspend"));
        QCOMPARE(fake.calls.at(2).method, QStringLiteral("RequestHibernate"));
        QCOMPARE(fake.calls.at(3).method, QStringLiteral("RequestLogout"));
        for (const auto &call : fake.calls) {
            QVERIFY(call.method != QStringLiteral("SetLocked"));
        }
        bus.disconnectFromBus("power-test");
    }

    void missingServiceDisablesPowerMenu()
    {
        PrivateBus privateBus;
        QVERIFY(privateBus.start());
        auto bus = QDBusConnection::connectToBus(privateBus.address(), "power-missing-test");
        PowerBackend power(bus);
        QVERIFY(!power.refresh());
        QVERIFY(!power.available());
        bus.disconnectFromBus("power-missing-test");
    }
};

QTEST_GUILESS_MAIN(PowerBackendTest)
#include "test_powerbackend.moc"
