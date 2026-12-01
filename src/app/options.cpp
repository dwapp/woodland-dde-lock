#include "options.h"

#include <QRegularExpression>

QString optionsHelp()
{
    return QStringLiteral(
        "Usage: woodland-dde-lock [options]\n"
        "Lock the current woodland session using ext-session-lock-v1.\n\n"
        "Options:\n"
        "  --help                         Show this help and exit.\n"
        "  --no-wallpaper                 Do not read DDE wallpaper; use a transparent\n"
        "                                 background. The compositor must provide a\n"
        "                                 wallpaper below the lock surface, otherwise\n"
        "                                 transparent desktop content may be visible.\n"
        "  --smoke-auto-unlock-ms=<1..60000>\n"
        "                                 Unlock automatically for protocol smoke tests.\n");
}

Options parseOptions(int argc, char **argv)
{
    Options options;
    for (int i = 1; i < argc; ++i) {
        const QString argument = QString::fromLocal8Bit(argv[i]);
        if (argument == "--help" || argument == "-h") {
            options.showHelp = true;
            continue;
        }
        if (argument == "--no-wallpaper") {
            options.noWallpaper = true;
            continue;
        }
        static const QRegularExpression smokePattern(
            QStringLiteral("^--smoke-auto-unlock-ms=([0-9]+)$"));
        const auto match = smokePattern.match(argument);
        if (match.hasMatch()) {
            bool ok = false;
            const int timeout = match.captured(1).toInt(&ok);
            if (ok && timeout >= 1 && timeout <= 60000) {
                options.smokeAutoUnlockMs = timeout;
                continue;
            }
        }
        options.valid = false;
        options.error = QStringLiteral("Unknown or invalid option: %1\n%2")
                            .arg(argument, optionsHelp());
        return options;
    }
    return options;
}
