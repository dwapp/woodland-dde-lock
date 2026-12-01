#include "fakeauthenticate.h"

#include <QDBusMessage>

#include <cerrno>
#include <unistd.h>

namespace {
constexpr auto serviceName = "org.deepin.dde.Authenticate1";
constexpr auto servicePath = "/org/deepin/dde/Authenticate1";
constexpr auto sessionPath = "/org/deepin/dde/Authenticate1/Session/1";
}

FakeAuthSession::FakeAuthSession(QObject *parent)
    : QObject(parent)
{
}

int FakeAuthSession::Start(int flags, int timeout)
{
    startFlags = flags;
    startTimeout = timeout;
    return 8;
}

int FakeAuthSession::End(int flags)
{
    endFlags = flags;
    return 0;
}

void FakeAuthSession::Quit()
{
    ++quitCount;
}

void FakeAuthSession::SetTokenByFD(int flags, const QDBusUnixFileDescriptor &fd)
{
    tokenFlags = flags;
    token.clear();
    if (!fd.isValid()) {
        return;
    }
    const int readFd = dup(fd.fileDescriptor());
    if (readFd < 0) {
        return;
    }
    char buffer[256];
    for (;;) {
        const ssize_t count = read(readFd, buffer, sizeof(buffer));
        if (count > 0) {
            token.append(buffer, static_cast<qsizetype>(count));
        } else if (count < 0 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
    close(readFd);
    tokenSize = token.size();
}

FakeAuthenticate::FakeAuthenticate(const QDBusConnection &connection, QObject *parent)
    : QObject(parent)
    , bus(connection)
    , session(new FakeAuthSession(this))
{
}

FakeAuthenticate::~FakeAuthenticate()
{
    bus.unregisterObject(sessionPath);
    bus.unregisterObject(servicePath);
}

bool FakeAuthenticate::registerService()
{
    if (!bus.registerService(serviceName)) {
        return false;
    }
    ownerName = uniqueConnectionName(bus);
    if (!bus.registerObject(servicePath, this,
                            QDBusConnection::ExportAllProperties |
                                QDBusConnection::ExportAllSlots)) {
        return false;
    }
    return bus.registerObject(sessionPath, session,
                              QDBusConnection::ExportAllProperties |
                                  QDBusConnection::ExportAllSlots |
                                  QDBusConnection::ExportAllSignals);
}

void FakeAuthenticate::emitStatus(int flag, int state, const QString &message)
{
    QDBusMessage signal = QDBusMessage::createSignal(
        sessionPath, QStringLiteral("org.deepin.dde.Authenticate1.Session"),
        QStringLiteral("Status"));
    signal.setArguments({flag, state, message});
    bus.send(signal);
}

QString FakeAuthenticate::Authenticate(const QString &user, int flags, int appType)
{
    lastUser = user;
    lastFlags = flags;
    lastAppType = appType;
    return sessionPath;
}

QString FakeAuthenticate::uniqueConnectionName(const QDBusConnection &connection)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetNameOwner"));
    message.setArguments({QString::fromLatin1(serviceName)});
    const QDBusMessage reply = connection.call(message);
    return reply.arguments().value(0).toString();
}
