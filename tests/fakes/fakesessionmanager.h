#pragma once

#include <QDBusConnection>
#include <QObject>

class FakeSessionManager : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.SessionManager1")
public:
    struct Call {
        QString method;
    };
    explicit FakeSessionManager(const QDBusConnection &bus, QObject *parent = nullptr);
    bool registerService();
    QList<Call> calls;
    bool shutdown = true;
    bool reboot = false;
    bool suspend = true;
    bool hibernate = true;
    bool logout = true;

public slots:
    bool CanShutdown() { return shutdown; }
    bool CanReboot() { return reboot; }
    bool CanSuspend() { return suspend; }
    bool CanHibernate() { return hibernate; }
    bool CanLogout() { return logout; }
    void RequestShutdown() { calls.append({QStringLiteral("RequestShutdown")}); }
    void RequestReboot() { calls.append({QStringLiteral("RequestReboot")}); }
    void RequestSuspend() { calls.append({QStringLiteral("RequestSuspend")}); }
    void RequestHibernate() { calls.append({QStringLiteral("RequestHibernate")}); }
    void RequestLogout() { calls.append({QStringLiteral("RequestLogout")}); }
    void SetLocked(bool locked);

private:
    QDBusConnection m_bus;
};
