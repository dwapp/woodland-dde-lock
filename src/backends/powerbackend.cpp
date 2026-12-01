#include "powerbackend.h"

#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>

namespace {
constexpr auto serviceName = "org.deepin.dde.SessionManager1";
constexpr auto servicePath = "/org/deepin/dde/SessionManager1";
constexpr auto interfaceName = "org.deepin.dde.SessionManager1";
}

PowerBackend::PowerBackend(QDBusConnection bus, QObject *parent)
    : QObject(parent)
    , m_bus(std::move(bus))
{
}

PowerBackend::~PowerBackend() = default;

bool PowerBackend::refresh()
{
    if (!m_bus.isConnected() ||
        !m_bus.interface()->isServiceRegistered(serviceName)) {
        m_available = false;
        emit availableChanged();
        return false;
    }
    m_session = std::make_unique<QDBusInterface>(
        serviceName, servicePath, interfaceName, m_bus);
    if (!m_session->isValid()) {
        m_available = false;
        emit availableChanged();
        return false;
    }
    m_available = true;
    m_shutdown = query("CanShutdown");
    m_reboot = query("CanReboot");
    m_suspend = query("CanSuspend");
    m_hibernate = query("CanHibernate");
    m_logout = query("CanLogout");
    emit availableChanged();
    emit capabilitiesChanged();
    return true;
}

bool PowerBackend::query(const char *method)
{
    QDBusReply<bool> reply = m_session->call(QString::fromLatin1(method));
    return reply.isValid() && reply.value();
}

void PowerBackend::request(Action action)
{
    if (!m_available || !m_session) {
        emit actionFailed(QStringLiteral("DDE session power service is unavailable"));
        return;
    }
    const char *method = nullptr;
    bool allowed = false;
    switch (action) {
    case Shutdown:
        method = "RequestShutdown";
        allowed = m_shutdown;
        break;
    case Reboot:
        method = "RequestReboot";
        allowed = m_reboot;
        break;
    case Suspend:
        method = "RequestSuspend";
        allowed = m_suspend;
        break;
    case Hibernate:
        method = "RequestHibernate";
        allowed = m_hibernate;
        break;
    case Logout:
        method = "RequestLogout";
        allowed = m_logout;
        break;
    }
    if (!allowed) {
        emit actionFailed(QStringLiteral("Power action is unavailable"));
        return;
    }
    m_session->call(QDBus::NoBlock, QString::fromLatin1(method));
}
