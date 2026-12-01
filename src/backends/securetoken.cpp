#include "securetoken.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

void SecureToken::wipe(QByteArray &payload)
{
    if (!payload.isEmpty()) {
        explicit_bzero(payload.data(), static_cast<size_t>(payload.size()));
    }
}

int SecureToken::writeTokenFd(const QString &password, QString *error)
{
    QByteArray payload = password.toUtf8();
    int fds[2] = {-1, -1};
    if (pipe2(fds, O_CLOEXEC) != 0) {
        if (error) {
            *error = QStringLiteral("Unable to create password pipe: %1")
                         .arg(QString::fromLocal8Bit(std::strerror(errno)));
        }
        wipe(payload);
        return -1;
    }

    qsizetype offset = 0;
    bool ok = true;
    while (offset < payload.size()) {
        const ssize_t written = write(fds[1], payload.constData() + offset,
                                      static_cast<size_t>(payload.size() - offset));
        if (written > 0) {
            offset += written;
        } else if (written < 0 && errno == EINTR) {
            continue;
        } else {
            ok = false;
            break;
        }
    }
    const int savedError = errno;
    close(fds[1]);
    wipe(payload);
    if (!ok) {
        close(fds[0]);
        if (error) {
            *error = QStringLiteral("Unable to write password pipe: %1")
                         .arg(QString::fromLocal8Bit(std::strerror(savedError)));
        }
        return -1;
    }
    return fds[0];
}
