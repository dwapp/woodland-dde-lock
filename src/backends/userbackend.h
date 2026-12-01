#pragma once

#include <QAbstractListModel>
#include <QDBusConnection>
#include <QSet>

class UserBackend : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QString switchProgram READ switchProgram WRITE setSwitchProgram)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        UidRole,
        DisplayNameRole,
        IconRole,
        LoggedInRole,
        CurrentRole,
        NoPasswordRole,
    };
    Q_ENUM(Role)

    explicit UserBackend(QDBusConnection bus, QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool switchToUser(const QString &name);
    Q_INVOKABLE QString currentUserName() const;
    Q_INVOKABLE QString userObjectPath(const QString &name) const;
    bool available() const { return m_available; }
    QString switchProgram() const { return m_switchProgram; }
    void setSwitchProgram(const QString &program) { m_switchProgram = program; }

signals:
    void availableChanged();
    void switchFailed(const QString &message);

private:
    struct User {
        QString path;
        QString name;
        QString uid;
        QString displayName;
        QString icon;
        bool loggedIn = false;
        bool noPassword = false;
    };
    void addFallbackUser();
    QDBusConnection m_bus;
    QList<User> m_users;
    bool m_available = false;
    QString m_switchProgram = QStringLiteral("dde-switchtogreeter");
};
