#include "userbackend.h"

#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <pwd.h>
#include <unistd.h>

namespace {
constexpr auto accountsService = "org.deepin.dde.Accounts1";
constexpr auto accountsPath = "/org/deepin/dde/Accounts1";
constexpr auto accountsInterface = "org.deepin.dde.Accounts1";
constexpr auto userInterface = "org.deepin.dde.Accounts1.User";
}

UserBackend::UserBackend(QDBusConnection bus, QObject *parent)
    : QAbstractListModel(parent), m_bus(std::move(bus)) {}

int UserBackend::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_users.size();
}

QVariant UserBackend::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_users.size()) {
        return {};
    }
    const User &user = m_users.at(index.row());
    switch (role) {
    case NameRole: return user.name;
    case UidRole: return user.uid;
    case DisplayNameRole: return user.displayName.isEmpty() ? user.name : user.displayName;
    case IconRole: return user.icon;
    case LoggedInRole: return user.loggedIn;
    case CurrentRole: return user.name == currentUserName();
    case NoPasswordRole: return user.noPassword;
    default: return {};
    }
}

QHash<int, QByteArray> UserBackend::roleNames() const
{
    return {{NameRole, "name"}, {UidRole, "uid"},
            {DisplayNameRole, "displayName"}, {IconRole, "icon"},
            {LoggedInRole, "loggedIn"}, {CurrentRole, "current"},
            {NoPasswordRole, "noPassword"}};
}

void UserBackend::refresh()
{
    beginResetModel();
    m_users.clear();
    m_available = false;
    if (m_bus.isConnected() && m_bus.interface()->isServiceRegistered(accountsService)) {
        QDBusInterface accounts(accountsService, accountsPath, accountsInterface, m_bus);
        const QStringList paths = accounts.property("UserList").toStringList();
        for (const QString &path : paths) {
            QDBusInterface object(accountsService, path, userInterface, m_bus);
            if (!object.isValid() || object.property("SystemAccount").toBool()) {
                continue;
            }
            User user;
            user.path = path;
            user.name = object.property("UserName").toString();
            user.uid = object.property("Uid").toString();
            user.displayName = object.property("FullName").toString();
            user.icon = object.property("IconFile").toString();
            user.noPassword = object.property("NoPasswdLogin").toBool();
            if (!user.name.isEmpty()) {
                m_users.append(user);
            }
        }
        m_available = !m_users.isEmpty();
    }
    if (m_users.isEmpty()) {
        addFallbackUser();
    }
    QDBusInterface logined(QStringLiteral("org.deepin.dde.Logined"),
                           QStringLiteral("/org/deepin/dde/Logined"),
                           QStringLiteral("org.deepin.dde.Logined"), m_bus);
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(
        logined.property("UserList").toString().toUtf8(), &error);
    QSet<QString> loggedUids;
    if (error.error == QJsonParseError::NoError) {
        const QJsonArray logged = document.object().value(QStringLiteral("LoggedInUsers")).toArray();
        for (const QJsonValue &entry : logged) {
            loggedUids.insert(QString::number(entry.toObject().value(QStringLiteral("Uid")).toInt()));
        }
    }
    for (User &user : m_users) {
        user.loggedIn = loggedUids.contains(user.uid);
    }
    endResetModel();
    emit availableChanged();
}

void UserBackend::addFallbackUser()
{
    User user;
    user.name = currentUserName();
    user.uid = QString::number(getuid());
    user.displayName = user.name;
    user.loggedIn = true;
    m_users.append(user);
}

QString UserBackend::currentUserName() const
{
    const struct passwd *entry = getpwuid(getuid());
    return entry && entry->pw_name ? QString::fromLocal8Bit(entry->pw_name) : QString();
}

QString UserBackend::userObjectPath(const QString &name) const
{
    for (const User &user : m_users) {
        if (user.name == name) {
            return user.path;
        }
    }
    return {};
}

bool UserBackend::switchToUser(const QString &name)
{
    if (name.isEmpty() || name.contains(QLatin1Char('/')) || name.startsWith(QLatin1Char('-'))) {
        emit switchFailed(QStringLiteral("Invalid user name"));
        return false;
    }
    if (QStandardPaths::findExecutable(m_switchProgram).isEmpty() &&
        !QFileInfo::exists(m_switchProgram)) {
        emit switchFailed(QStringLiteral("dde-switchtogreeter unavailable"));
        return false;
    }
    if (!QProcess::startDetached(m_switchProgram, {name})) {
        emit switchFailed(QStringLiteral("Unable to start dde-switchtogreeter"));
        return false;
    }
    return true;
}
