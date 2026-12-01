#include "lockcontroller.h"

LockController::LockController(AuthBackend *auth, LockSetter setLocked,
                               Quitter quit, QObject *parent)
    : QObject(parent)
    , m_auth(auth)
    , m_setLocked(std::move(setLocked))
    , m_quit(std::move(quit))
{
    connect(m_auth, &AuthBackend::unlockRequested, this, [this] {
        requestUnlock(QStringLiteral("authentication"));
    });
}

void LockController::protocolLocked()
{
    emit diagnostic(QStringLiteral("{\"event\":\"locked\"}"));
    emit lockEstablished();
}

void LockController::protocolFinished()
{
    if (!m_unlockStarted) {
        emit diagnostic(QStringLiteral("{\"event\":\"lock-finished\"}"));
        m_quit(1);
    }
}

void LockController::unlockForSmoke()
{
    requestUnlock(QStringLiteral("smoke-timer"));
}

void LockController::requestUnlock(const QString &reason)
{
    if (m_unlockStarted) {
        return;
    }
    m_unlockStarted = true;
    m_setLocked(false);
    emit diagnostic(QStringLiteral("{\"event\":\"unlocked\",\"reason\":\"%1\"}").arg(reason));
    m_quit(0);
}
