#include "../../src/app/options.h"

#include <QtTest>

class OptionsTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultIsOpaque()
    {
        QByteArray a0("woodland-dde-lock"), a1("--smoke-auto-unlock-ms=100");
        char *argv[] = {a0.data(), a1.data()};
        Options o = parseOptions(2, argv);
        QVERIFY2(o.valid, qPrintable(o.error));
        QVERIFY(!o.noWallpaper);
        QCOMPARE(o.smokeAutoUnlockMs, 100);
        QVERIFY(!o.showHelp);
    }

    void transparentIsExplicit()
    {
        QByteArray a0("woodland-dde-lock"), a1("--no-wallpaper");
        char *argv[] = {a0.data(), a1.data()};
        Options o = parseOptions(2, argv);
        QVERIFY(o.valid);
        QVERIFY(o.noWallpaper);
        QCOMPARE(o.smokeAutoUnlockMs, -1);
    }

    void helpIsSupported()
    {
        QByteArray a0("woodland-dde-lock"), a1("--help");
        char *argv[] = {a0.data(), a1.data()};
        Options o = parseOptions(2, argv);
        QVERIFY(o.valid);
        QVERIFY(o.showHelp);
        QVERIFY(optionsHelp().contains("--no-wallpaper"));
        QVERIFY(optionsHelp().contains("transparent"));
        QVERIFY(optionsHelp().contains("wallpaper"));
    }

    void unknownOptionFails()
    {
        QByteArray a0("woodland-dde-lock"), a1("--wat");
        char *argv[] = {a0.data(), a1.data()};
        QVERIFY(!parseOptions(2, argv).valid);
    }

    void invalidSmokeTimeoutFails()
    {
        QByteArray a0("woodland-dde-lock"), a1("--smoke-auto-unlock-ms=0");
        char *argv[] = {a0.data(), a1.data()};
        QVERIFY(!parseOptions(2, argv).valid);
    }
};

QTEST_GUILESS_MAIN(OptionsTest)
#include "test_options.moc"
