#pragma once

#include <QObject>
#include <QScreen>
#include <QTimer>

class ScreenController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString activeScreenName READ activeScreenName NOTIFY activeScreenNameChanged)

public:
    explicit ScreenController(QObject *parent = nullptr);
    Q_INVOKABLE bool isInteractive(QScreen *surfaceScreen) const;
    QString activeScreenName() const;
    void updateFromCursor();

signals:
    void activeScreenNameChanged();

private:
    QTimer m_cursorTimer;
};
