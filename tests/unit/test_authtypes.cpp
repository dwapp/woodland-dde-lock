#include "../../src/backends/authtypes.h"

#include <QtTest>

class AuthTypesTest : public QObject
{
    Q_OBJECT
private slots:
    void valuesMatchDde()
    {
        QCOMPARE(int(AuthType::Password), 1);
        QCOMPARE(int(AuthType::Fingerprint), 2);
        QCOMPARE(int(AuthType::All), -1);
        QCOMPARE(int(AppType::Lock), 2);
        QCOMPARE(int(AuthState::Success), 0);
        QCOMPARE(int(AuthState::Failure), 1);
        QCOMPARE(int(AuthState::Started), 8);
    }
};

QTEST_GUILESS_MAIN(AuthTypesTest)
#include "test_authtypes.moc"
