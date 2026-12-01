#pragma once

#include "authtypes.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QObject>
#include <QPointer>
#include <memory>

class AuthBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool unavailable READ unavailable NOTIFY unavailableChanged)
    Q_PROPERTY(bool authenticated READ authenticated NOTIFY authenticatedChanged)

public:
    AuthBackend(QDBusConnection bus, QString username, QObject *parent = nullptr);
    bool createSession();
    bool start(AuthType type);
    Q_INVOKABLE void submitPassword(const QString &password);
    Q_INVOKABLE void cancel();

    QString sessionPath() const { return m_sessionPath; }
    QString sessionService() const { return m_sessionService; }
    QString statusText() const { return m_statusText; }
    bool busy() const { return m_busy; }
    bool unavailable() const { return m_unavailable; }
    bool authenticated() const { return m_authenticated; }

signals:
    void statusTextChanged();
    void busyChanged();
    void unavailableChanged(bool unavailable);
    void authenticatedChanged();
    void unlockRequested();
    void statusReceived(int type, int state, const QString &message);

private slots:
    void onStatus(int type, int state, const QString &message);

private:
    void setUnavailable(bool unavailable);
    void setStatusText(const QString &text);
    void setBusy(bool busy);
    QDBusConnection m_bus;
    QString m_username;
    QString m_sessionPath;
    QString m_sessionService;
    std::unique_ptr<QDBusInterface> m_authenticate;
    std::unique_ptr<QDBusInterface> m_session;
    QString m_statusText;
    bool m_busy = false;
    bool m_unavailable = false;
    bool m_authenticated = false;
    bool m_isMfa = false;
    quint64 m_generation = 0;
};
