#include "fakeaccounts.h"

FakeAccounts::FakeAccounts(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus) {}

bool FakeAccounts::registerService()
{
    return m_bus.registerService(QStringLiteral("org.deepin.dde.Accounts1")) &&
        m_bus.registerObject(QStringLiteral("/org/deepin/dde/Accounts1"), this,
                             QDBusConnection::ExportAllProperties |
                                 QDBusConnection::ExportAllSlots);
}

void FakeAccounts::addUser(FakeAccountUser *user)
{
    user->setParent(this);
    const QString path = QStringLiteral("/org/deepin/dde/Accounts1/User%1").arg(user->uid);
    m_paths.append(path);
    m_users.insert(user->userName, user);
    m_pathsByName.insert(user->userName, path);
    m_bus.registerObject(path, user,
                         QDBusConnection::ExportAllProperties |
                             QDBusConnection::ExportAllSlots);
}

QString FakeAccounts::FindUserByName(const QString &name)
{
    return m_pathsByName.value(name);
}

QString FakeAccounts::FindUserById(const QString &uid)
{
    for (auto it = m_pathsByName.cbegin(); it != m_pathsByName.cend(); ++it) {
        if (m_users.value(it.key())->uid == uid) {
            return it.value();
        }
    }
    return {};
}

FakeLogined::FakeLogined(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus) {}

bool FakeLogined::registerService()
{
    return m_bus.registerService(QStringLiteral("org.deepin.dde.Logined")) &&
        m_bus.registerObject(QStringLiteral("/org/deepin/dde/Logined"), this,
                             QDBusConnection::ExportAllProperties);
}
