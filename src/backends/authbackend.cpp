#include "authbackend.h"
#include "securetoken.h"

#include <QDBusConnectionInterface>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <unistd.h>

namespace {
constexpr auto serviceName = "org.deepin.dde.Authenticate1";
constexpr auto servicePath = "/org/deepin/dde/Authenticate1";
constexpr auto interfaceName = "org.deepin.dde.Authenticate1";
constexpr auto sessionInterfaceName = "org.deepin.dde.Authenticate1.Session";
}

AuthBackend::AuthBackend(QDBusConnection bus, QString username, QObject *parent)
    : QObject(parent)
    , m_bus(std::move(bus))
    , m_username(std::move(username))
{
}

bool AuthBackend::createSession()
{
    ++m_generation;
    m_session.reset();
    m_authenticate.reset();
    m_sessionPath.clear();
    m_sessionService.clear();
    m_authenticated = false;

    if (!m_bus.isConnected()) {
        setUnavailable(true);
        setStatusText(QStringLiteral("D-Bus is not connected"));
        return false;
    }
    const QDBusReply<QString> owner = m_bus.interface()->serviceOwner(serviceName);
    if (!owner.isValid() || owner.value().isEmpty()) {
        setUnavailable(true);
        setStatusText(QStringLiteral("DDE authentication service is unavailable"));
        return false;
    }

    m_authenticate = std::make_unique<QDBusInterface>(
        owner.value(), servicePath, interfaceName, m_bus);
    if (!m_authenticate->isValid()) {
        setUnavailable(true);
        setStatusText(m_authenticate->lastError().message());
        return false;
    }
    const int flags = m_authenticate->property("SupportedFlags").toInt();
    QDBusReply<QString> reply = m_authenticate->call(
        QStringLiteral("Authenticate"), m_username, flags, int(AppType::Lock));
    if (!reply.isValid() || !reply.value().startsWith(QLatin1Char('/'))) {
        setUnavailable(true);
        setStatusText(reply.error().message());
        return false;
    }

    m_sessionService = owner.value();
    m_sessionPath = reply.value();
    m_session = std::make_unique<QDBusInterface>(
        m_sessionService, m_sessionPath, sessionInterfaceName, m_bus);
    if (!m_session->isValid()) {
        setUnavailable(true);
        setStatusText(m_session->lastError().message());
        return false;
    }
    m_isMfa = m_session->property("IsMFA").toBool();
    const bool connected = m_bus.connect(
        m_sessionService, m_sessionPath, sessionInterfaceName,
        QStringLiteral("Status"), this,
        SLOT(onStatus(int,int,QString)));
    if (!connected) {
        setUnavailable(true);
        setStatusText(QStringLiteral("Unable to subscribe to authentication status"));
        return false;
    }
    setUnavailable(false);
    setStatusText(QString());
    return true;
}

bool AuthBackend::start(AuthType type)
{
    if (!m_session || !m_session->isValid()) {
        return false;
    }
    QDBusReply<int> reply = m_session->call(QStringLiteral("Start"), int(type), -1);
    if (!reply.isValid()) {
        setStatusText(reply.error().message());
        return false;
    }
    return true;
}

void AuthBackend::submitPassword(const QString &password)
{
    if (!m_session || m_authenticated) {
        return;
    }
    QString error;
    const int fd = SecureToken::writeTokenFd(password, &error);
    if (fd < 0) {
        setStatusText(error);
        return;
    }
    setBusy(true);
    m_session->call(QDBus::NoBlock, QStringLiteral("SetTokenByFD"),
                    int(AuthType::Password), QVariant::fromValue(QDBusUnixFileDescriptor(fd)));
    close(fd);
}

void AuthBackend::cancel()
{
    ++m_generation;
    m_authenticated = false;
    setBusy(false);
    if (m_session) {
        m_session->call(QDBus::NoBlock, QStringLiteral("End"), int(AuthType::All));
        m_session->call(QDBus::NoBlock, QStringLiteral("Quit"));
    }
}

void AuthBackend::setUnavailable(bool unavailable)
{
    if (m_unavailable == unavailable) {
        return;
    }
    m_unavailable = unavailable;
    emit unavailableChanged(unavailable);
}

void AuthBackend::setStatusText(const QString &text)
{
    if (m_statusText == text) {
        return;
    }
    m_statusText = text;
    emit statusTextChanged();
}

void AuthBackend::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void AuthBackend::onStatus(int type, int state, const QString &message)
{
    if (state == int(AuthState::Cancel)) {
        setBusy(false);
        return;
    }
    emit statusReceived(type, state, message);
    setBusy(false);
    if (!message.isEmpty()) {
        setStatusText(message);
    }
    const bool finalSuccess = state == int(AuthState::Success) &&
        ((!m_isMfa && type == int(AuthType::Password)) ||
         (m_isMfa && type == int(AuthType::All)));
    if (finalSuccess && !m_authenticated) {
        m_authenticated = true;
        emit authenticatedChanged();
        emit unlockRequested();
    }
}
