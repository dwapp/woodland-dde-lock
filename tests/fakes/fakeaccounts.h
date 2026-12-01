#pragma once

#include <QDBusConnection>
#include <QObject>

class FakeAccountUser : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.Accounts1.User")
    Q_PROPERTY(QString UserName MEMBER userName CONSTANT)
    Q_PROPERTY(QString Uid MEMBER uid CONSTANT)
    Q_PROPERTY(QString FullName MEMBER fullName CONSTANT)
    Q_PROPERTY(QString IconFile MEMBER iconFile CONSTANT)
    Q_PROPERTY(bool NoPasswdLogin MEMBER noPassword CONSTANT)
    Q_PROPERTY(bool SystemAccount MEMBER systemAccount CONSTANT)
    Q_PROPERTY(QStringList DesktopBackgrounds READ desktopBackgrounds)
    Q_PROPERTY(QString GreeterBackground MEMBER greeterBackground CONSTANT)
public:
    explicit FakeAccountUser(QObject *parent = nullptr) : QObject(parent) {}
    QStringList desktopBackgrounds() const
    {
        ++propertyReads;
        return backgrounds;
    }
    QString userName;
    QString uid;
    QString fullName;
    QString iconFile;
    QString greeterBackground;
    QStringList backgrounds;
    mutable int propertyReads = 0;
    bool noPassword = false;
    bool systemAccount = false;
};

class FakeAccounts : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.Accounts1")
    Q_PROPERTY(QStringList UserList READ userList CONSTANT)
public:
    explicit FakeAccounts(const QDBusConnection &bus, QObject *parent = nullptr);
    bool registerService();
    void addUser(FakeAccountUser *user);
    QStringList userList() const { return m_paths; }
    FakeAccountUser *user(const QString &name) const { return m_users.value(name); }

public slots:
    QString FindUserByName(const QString &name);
    QString FindUserById(const QString &uid);

private:
    QDBusConnection m_bus;
    QStringList m_paths;
    QHash<QString, FakeAccountUser *> m_users;
    QHash<QString, QString> m_pathsByName;
};

class FakeLogined : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.Logined")
    Q_PROPERTY(QString UserList MEMBER userList CONSTANT)
public:
    explicit FakeLogined(const QDBusConnection &bus, QObject *parent = nullptr);
    bool registerService();
    QString userList;
private:
    QDBusConnection m_bus;
};
