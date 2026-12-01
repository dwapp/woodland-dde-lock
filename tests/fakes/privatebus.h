#pragma once

#include <QProcess>
#include <QString>

class PrivateBus
{
public:
    PrivateBus() = default;
    ~PrivateBus();
    PrivateBus(const PrivateBus &) = delete;
    PrivateBus &operator=(const PrivateBus &) = delete;

    bool start();
    QString address() const { return m_address; }
    QString error() const { return m_error; }

private:
    QProcess m_process;
    QString m_address;
    QString m_error;
};
