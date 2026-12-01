#pragma once

#include <QDBusConnection>
#include <QObject>
#include <memory>

class QDBusInterface;

class PowerBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool canShutdown READ canShutdown NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canReboot READ canReboot NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canSuspend READ canSuspend NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canHibernate READ canHibernate NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canLogout READ canLogout NOTIFY capabilitiesChanged)

public:
    enum Action { Shutdown, Reboot, Suspend, Hibernate, Logout };
    Q_ENUM(Action)

    explicit PowerBackend(QDBusConnection bus, QObject *parent = nullptr);
    ~PowerBackend() override;
    bool refresh();
    Q_INVOKABLE void request(Action action);

    bool available() const { return m_available; }
    bool canShutdown() const { return m_shutdown; }
    bool canReboot() const { return m_reboot; }
    bool canSuspend() const { return m_suspend; }
    bool canHibernate() const { return m_hibernate; }
    bool canLogout() const { return m_logout; }

signals:
    void availableChanged();
    void capabilitiesChanged();
    void actionFailed(const QString &message);

private:
    bool query(const char *method);
    QDBusConnection m_bus;
    std::unique_ptr<QDBusInterface> m_session;
    bool m_available = false;
    bool m_shutdown = false;
    bool m_reboot = false;
    bool m_suspend = false;
    bool m_hibernate = false;
    bool m_logout = false;
};
