#include <QDBusMessage>
#include <QtTest>

class BuildTest : public QObject
{
    Q_OBJECT
private slots:
    void dbusTypeIsAvailable()
    {
        QCOMPARE(QMetaType::fromType<QDBusMessage>().isValid(), true);
    }
};

QTEST_GUILESS_MAIN(BuildTest)
#include "smokebuild.moc"
