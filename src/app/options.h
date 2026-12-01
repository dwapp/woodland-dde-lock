#pragma once

#include <QString>

struct Options {
    bool valid = true;
    bool noWallpaper = false;
    bool showHelp = false;
    int smokeAutoUnlockMs = -1;
    QString error;
};

Options parseOptions(int argc, char **argv);
QString optionsHelp();
