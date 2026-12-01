#include "wallpaperbackend.h"

#include <QDBusInterface>
#include <QDBusReply>

WallpaperBackend::WallpaperBackend(QDBusConnection bus, bool noWallpaper,
                                   UserBackend *users, QObject *parent)
    : QObject(parent)
    , m_bus(std::move(bus))
    , m_users(users)
    , m_transparent(noWallpaper)
{
}

void WallpaperBackend::reload()
{
    if (m_transparent || !m_users) {
        return;
    }
    QUrl next;
    QDBusInterface accounts(QStringLiteral("org.deepin.dde.Accounts1"),
                            QStringLiteral("/org/deepin/dde/Accounts1"),
                            QStringLiteral("org.deepin.dde.Accounts1"), m_bus);
    QDBusReply<QString> path = accounts.call(QStringLiteral("FindUserByName"),
                                             m_users->currentUserName());
    if (path.isValid() && path.value().startsWith(QLatin1Char('/'))) {
        QDBusInterface user(QStringLiteral("org.deepin.dde.Accounts1"), path.value(),
                            QStringLiteral("org.deepin.dde.Accounts1.User"), m_bus);
        const QStringList backgrounds = user.property("DesktopBackgrounds").toStringList();
        if (!backgrounds.isEmpty()) {
            next = normalize(backgrounds.constFirst());
        }
        if (next.isEmpty()) {
            next = normalize(user.property("GreeterBackground").toString());
        }
    }
    if (m_source != next) {
        m_source = next;
        emit sourceChanged();
    }
}

QUrl WallpaperBackend::normalize(const QString &path)
{
    if (path.startsWith(QLatin1Char('/'))) {
        return QUrl::fromLocalFile(path);
    }
    const QUrl url(path);
    if (url.isValid() && url.scheme() == QStringLiteral("file") && url.isLocalFile()) {
        return url;
    }
    return {};
}
