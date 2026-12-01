#include "../fakes/privatebus.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QtTest>

class PrivateBusTest : public QObject
{
    Q_OBJECT
private slots:
    void connectsToPrivateBus()
    {
        PrivateBus privateBus;
        QVERIFY2(privateBus.start(), qPrintable(privateBus.error()));
        QDBusConnection bus = QDBusConnection::connectToBus(privateBus.address(), "private-test");
        QVERIFY(bus.isConnected());
        QVERIFY(bus.interface()->isServiceRegistered(QStringLiteral("org.freedesktop.DBus")));
        bus.disconnectFromBus("private-test");
    }
};

QTEST_GUILESS_MAIN(PrivateBusTest)
#include "test_privatebus.moc"
