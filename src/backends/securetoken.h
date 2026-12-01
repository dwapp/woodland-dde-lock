#pragma once

#include <QByteArray>
#include <QString>

namespace SecureToken {
// On success the caller owns the returned read fd and must close it.
int writeTokenFd(const QString &password, QString *error);
void wipe(QByteArray &payload);
}
