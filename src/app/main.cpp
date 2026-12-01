#include "options.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QTextStream>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    const Options options = parseOptions(argc, argv);
    if (!options.valid) {
        QTextStream(stderr) << options.error;
        return 2;
    }
    if (options.showHelp) {
        QTextStream(stdout) << optionsHelp();
        return 0;
    }

    QQmlApplicationEngine engine;
    if (engine.rootObjects().isEmpty()) {
        QTextStream(stderr) << "Lock screen UI is not implemented yet.\n";
        return 1;
    }
    return app.exec();
}
