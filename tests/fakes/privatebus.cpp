#include "privatebus.h"

PrivateBus::~PrivateBus()
{
    if (m_process.state() == QProcess::NotRunning) {
        return;
    }
    m_process.terminate();
    if (!m_process.waitForFinished(2000)) {
        m_process.kill();
        m_process.waitForFinished(2000);
    }
}

bool PrivateBus::start()
{
    m_process.setProgram(QStringLiteral("dbus-daemon"));
    m_process.setArguments({QStringLiteral("--session"),
                            QStringLiteral("--print-address=1"),
                            QStringLiteral("--nofork")});
    m_process.setProcessChannelMode(QProcess::SeparateChannels);
    m_process.start();
    if (!m_process.waitForStarted(2000)) {
        m_error = m_process.errorString();
        return false;
    }
    if (!m_process.waitForReadyRead(2000)) {
        m_error = QStringLiteral("dbus-daemon did not print an address");
        return false;
    }
    m_address = QString::fromLocal8Bit(m_process.readLine()).trimmed();
    if (m_address.isEmpty()) {
        m_error = QStringLiteral("dbus-daemon returned an empty address");
        return false;
    }
    return true;
}
