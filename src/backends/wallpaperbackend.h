#pragma once

#include "userbackend.h"

#include <QDBusConnection>
#include <QUrl>

class WallpaperBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source NOTIFY sourceChanged)
    Q_PROPERTY(bool transparent READ transparent CONSTANT)

public:
    WallpaperBackend(QDBusConnection bus, bool noWallpaper,
                     UserBackend *users, QObject *parent = nullptr);
    Q_INVOKABLE void reload();
    QUrl source() const { return m_source; }
    bool transparent() const { return m_transparent; }

signals:
    void sourceChanged();

private:
    static QUrl normalize(const QString &path);
    QDBusConnection m_bus;
    UserBackend *m_users;
    QUrl m_source;
    bool m_transparent;
};
