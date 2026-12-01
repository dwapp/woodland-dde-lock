#include "screencontroller.h"

#include <QCursor>
#include <QGuiApplication>

ScreenController::ScreenController(QObject *parent)
    : QObject(parent)
{
    connect(&m_cursorTimer, &QTimer::timeout, this, &ScreenController::updateFromCursor);
    m_cursorTimer.start(100);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &ScreenController::updateFromCursor);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &ScreenController::updateFromCursor);
}

bool ScreenController::isInteractive(QScreen *surfaceScreen) const
{
    QScreen *active = QGuiApplication::screenAt(QCursor::pos());
    if (!active) {
        active = QGuiApplication::primaryScreen();
    }
    return surfaceScreen && surfaceScreen == active;
}

QString ScreenController::activeScreenName() const
{
    QScreen *active = QGuiApplication::screenAt(QCursor::pos());
    if (!active) {
        active = QGuiApplication::primaryScreen();
    }
    return active ? active->name() : QString();
}

void ScreenController::updateFromCursor()
{
    emit activeScreenNameChanged();
}
