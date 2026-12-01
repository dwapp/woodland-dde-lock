#pragma once

#include "../backends/authbackend.h"

#include <QObject>
#include <functional>

class LockController : public QObject
{
    Q_OBJECT
public:
    using LockSetter = std::function<void(bool)>;
    using Quitter = std::function<void(int)>;

    LockController(AuthBackend *auth, LockSetter setLocked, Quitter quit,
                   QObject *parent = nullptr);
    void protocolLocked();
    void protocolFinished();
    void unlockForSmoke();
    bool unlockStarted() const { return m_unlockStarted; }

signals:
    void diagnostic(const QString &jsonLine);
    void lockEstablished();

private:
    void requestUnlock(const QString &reason);
    AuthBackend *m_auth;
    LockSetter m_setLocked;
    Quitter m_quit;
    bool m_unlockStarted = false;
};
