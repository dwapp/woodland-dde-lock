#pragma once

#include <QDBusConnection>
#include <QDBusUnixFileDescriptor>
#include <QObject>

class FakeAuthSession : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.Authenticate1.Session")
    Q_PROPERTY(bool IsMFA READ isMFA CONSTANT)
    Q_PROPERTY(QString Prompt READ prompt CONSTANT)

public:
    explicit FakeAuthSession(QObject *parent = nullptr);
    bool isMFA() const { return m_isMfa; }
    QString prompt() const { return QString(); }
    void setMfa(bool value) { m_isMfa = value; }

    int startFlags = 0;
    int startTimeout = 0;
    int endFlags = 0;
    int quitCount = 0;
    int tokenFlags = 0;
    int tokenSize = -1;
    QByteArray token;

public slots:
    int Start(int flags, int timeout);
    int End(int flags);
    void Quit();
    void SetTokenByFD(int flags, const QDBusUnixFileDescriptor &fd);

signals:
    void Status(int flag, int state, const QString &message);

private:
    bool m_isMfa = false;
};

class FakeAuthenticate : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.Authenticate1")
    Q_PROPERTY(int SupportedFlags READ supportedFlags CONSTANT)

public:
    explicit FakeAuthenticate(const QDBusConnection &bus, QObject *parent = nullptr);
    ~FakeAuthenticate() override;
    bool registerService();
    int supportedFlags() const { return m_supportedFlags; }
    void emitStatus(int flag, int state, const QString &message);

    QDBusConnection bus;
    FakeAuthSession *session = nullptr;
    QString ownerName;
    QString lastUser;
    int lastFlags = 0;
    int lastAppType = 0;
    int m_supportedFlags = 1;

public slots:
    QString Authenticate(const QString &user, int flags, int appType);

private:
    static QString uniqueConnectionName(const QDBusConnection &connection);
};
