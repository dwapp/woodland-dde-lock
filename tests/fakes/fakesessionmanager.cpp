#include "fakesessionmanager.h"

FakeSessionManager::FakeSessionManager(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
}

bool FakeSessionManager::registerService()
{
    return m_bus.registerService(QStringLiteral("org.deepin.dde.SessionManager1")) &&
        m_bus.registerObject(QStringLiteral("/org/deepin/dde/SessionManager1"), this,
                             QDBusConnection::ExportAllSlots);
}

void FakeSessionManager::SetLocked(bool locked)
{
    Q_UNUSED(locked);
    calls.append({QStringLiteral("SetLocked")});
}
