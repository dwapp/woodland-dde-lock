# woodland-dde-lock 实现计划

> **面向 AI 代理的工作者：** 必需子技能：使用 superpowers:subagent-driven-development（推荐）或 superpowers:executing-plans 逐任务实现此计划。步骤使用复选框（`- [ ]`）语法来跟踪进度。

**目标：** 实现 woodland 下专用的一次性 Qt/QML 锁屏客户端，提供 deepin 认证、电源菜单、用户切换与壁纸。

**架构：** `WlSessionLock` 负责每输出的 ext-session-lock surface；四个 C++ 后端分别连接 Authenticate1、SessionManager1、Accounts1/Logined 与 Accounts1.User。认证后端只发协议解锁，不同步 DDE `Locked`。测试以 Qt Test 加私有 D-Bus fake service 为主，headless woodland 验证真实协议握手。

**技术栈：** C++20、CMake、Qt6 Core/Gui/Quick/Qml/DBus/Test、qt-session-lock v2.1.0、DDE D-Bus。

---

## 文件结构

| 文件 | 职责 |
| --- | --- |
| `CMakeLists.txt` | 构建、submodule 构建产物路径、测试与安装 |
| `.gitmodules` | qt-session-lock 子模块 |
| `src/app/main.cpp` | 参数、Wayland/QML 初始化、后端装配与退出 |
| `src/app/lockcontroller.{h,cpp}` | 协议解锁与认证状态到应用退出的单一入口 |
| `src/backends/authtypes.h` | AuthType/AppType/AuthState 数值定义 |
| `src/backends/authbackend.{h,cpp}` | Authenticate1 会话生命周期、FD 口令、状态机 |
| `src/backends/powerbackend.{h,cpp}` | SessionManager1 能力查询与动作 |
| `src/backends/userbackend.{h,cpp}` | 账户列表、登录用户 JSON、切换用户 |
| `src/backends/wallpaperbackend.{h,cpp}` | 壁纸路径归一化、透明开关与回退 |
| `src/qml/Main.qml` | WlSessionLock、各输出背景与交互路由 |
| `src/qml/LockView.qml` | 时间、认证输入、电源/用户菜单入口 |
| `src/qml/ShutdownView.qml` | 五个电源动作 |
| `src/qml/UserList.qml` | 用户列表与切换 |
| `src/qml/LockScreen.qml` | 被 WlSessionLock 动态实例化的单输出根组件 |
| `tests/fakes/` | 私有 D-Bus 上的可复用 fake DDE service |
| `tests/unit/` | 后端与 QML 测试 |
| `tests/smoke/` | woodland headless 握手、认证成功、失败重试与透明参数 |
| `docs/reference-dbus.md` | 精确 D-Bus 名称、路径、方法、状态值 |

**测试总入口：** `cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build -j && ctest --test-dir build --output-on-failure`。任何任务都不能用删除测试、跳过失败断言或放宽断言来转绿。

**服务替身约束：** 测试使用 `DBUS_SYSTEM_BUS_ADDRESS`/`DBUS_SESSION_BUS_ADDRESS` 指向私有 bus；禁止连接、停止或覆盖真实 deepin 服务。fake 只实现测试需要的接口，不进入安装目标。

**协议约束：** 不修改 woodland 核心。qt-session-lock 固定上游 tag `v2.1.0`。`WlSessionLock.locked` 是请求状态，不是服务端 `locked` 事件的回执；握手通过 `Command::requestLock` 与 `Command::requestUnlock` 观察。允许在子模块上提交一个最小补丁：把已有的 `requestLock`（实际由服务端 `locked` 回调发出）和 `requestUnlock`（服务端 `finished` 回调发出）分别转接为 `protocolLocked/protocolFinished` 信号，并在 `WlSessionLockSurface` 暴露只读 `QScreen *screen`；不得改变上游协议语义。

**认证口径：** 以 snipe/v25 的 `SetTokenByFD(int, unix fd)` 为唯一口令通道。规格中旧 `SetToken` 描述由本计划更新为实际接口；不在首版实现 v20 加密或本地 PAM fallback。

---

### 任务 1：构建骨架与固定 qt-session-lock

**文件：**
- 创建：`.gitmodules`
- 创建：`CMakeLists.txt`
- 创建：`src/app/main.cpp`
- 创建：`tests/unit/smokebuild.cpp`
- 创建：`.github/workflows/build.yml`

- [ ] **步骤 1：添加并固定子模块**

```bash
git submodule add https://github.com/waycrate/qt-session-lock.git third_party/qt-session-lock
cd third_party/qt-session-lock && git checkout v2.1.0 && cd ../..
```

子模块 URL 为 `https://github.com/waycrate/qt-session-lock.git`，路径为 `third_party/qt-session-lock`。

- [ ] **步骤 2：写一个要求 Qt6 DBus/Test 存在的失败构建测试**

创建 `tests/unit/smokebuild.cpp`：

```cpp
#include <QDBusConnection>
#include <QtTest>

class BuildTest : public QObject
{
    Q_OBJECT
private slots:
    void dbusTypeIsAvailable()
    {
        QCOMPARE(QMetaType::fromType<QDBusMessage>().isValid(), true);
    }
};
QTEST_GUILESS_MAIN(BuildTest)
#include "smokebuild.moc"
```

创建 `CMakeLists.txt`，先只包含 `find_package`、`add_subdirectory(third_party/qt-session-lock)`、测试目标和以下占位可执行目标；子模块提供 `SessionLockQtInterface`、`SessionLockQtQml` 与 `SessionLockQtQmlplugin` 目标：

```cmake
cmake_minimum_required(VERSION 3.20)
project(woodland-dde-lock VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
include(CTest)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick DBus Test WaylandClient)
add_subdirectory(third_party/qt-session-lock)
add_executable(woodland-dde-lock src/app/main.cpp)
target_link_libraries(woodland-dde-lock PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus SessionLockQtInterface)
add_executable(smokebuild-test tests/unit/smokebuild.cpp)
target_link_libraries(smokebuild-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME smokebuild COMMAND smokebuild-test)
```

- [ ] **步骤 3：实现最小入口并验证构建**

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>
int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    return engine.rootObjects().isEmpty() ? 0 : app.exec();
}
```

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

预期：`smokebuild` PASS；主程序尚无锁屏功能。

- [ ] **步骤 4：添加最小协议适配补丁**

上游已把服务端 `ext_session_lock_v1_locked()` 转成 `QWaylandExtSessionLockManagerIntegration::requestLock`，把 `finished()` 转成 `requestUnlock`；不要重新发明协议状态。补丁在 manager 的 public signals 增加 `protocolLocked()` 与 `protocolFinished()`，并在上述两个回调里依次 emit 原信号与新信号。`WlSessionLockSurface` 增加只读 `QScreen *screen`，`setScreen(QScreen*)` 保存指针；增加 `Q_PROPERTY(QScreen* screen READ screen CONSTANT)`。

在子模块内提交：

```bash
git -C third_party/qt-session-lock add src/qml/SessionLock.* src/qwaylandextsessionlockmanagerintegration.*
git -C third_party/qt-session-lock commit -m "Expose protocol state and surface screen"
```

主仓只记录子模块 commit；不复制子模块源码进主仓。

- [ ] **步骤 5：添加最小 CI 与提交**

`.github/workflows/build.yml` 在 Ubuntu 上安装 Qt6 Base/Declarative/Wayland 开发包、`libwayland-dev`、`wayland-protocols`、`extra-cmake-modules`、`cmake`、`ninja-build`、`g++`，使用 `git submodule update --init --recursive`，再运行上述三条构建测试命令。缺少私有 Qt Wayland 头时，安装发行版对应 `qt6-wayland-dev` 与 private headers 包。

```bash
git add .gitmodules CMakeLists.txt src/app/main.cpp tests/unit/smokebuild.cpp .github/workflows/build.yml third_party/qt-session-lock
git commit -m "build: add Qt and session-lock project skeleton"
```

---

### 任务 2：命令行参数与透明壁纸安全开关

**文件：**
- 创建：`src/app/options.{h,cpp}`
- 创建：`tests/unit/test_options.cpp`
- 修改：`CMakeLists.txt`

- [ ] **步骤 1：写失败的参数测试**

```cpp
#include "../../src/app/options.h"
#include <QtTest>
class OptionsTest : public QObject
{
    Q_OBJECT
private slots:
    void defaultIsOpaque()
    {
        QByteArray a0("woodland-dde-lock"), a1("--smoke-auto-unlock-ms=100");
        char *argv[] = {a0.data(), a1.data()};
        Options o = parseOptions(2, argv);
        QVERIFY(o.valid);
        QVERIFY(!o.noWallpaper);
        QCOMPARE(o.smokeAutoUnlockMs, 100);
    }
    void transparentIsExplicit()
    {
        QByteArray a0("woodland-dde-lock"), a1("--no-wallpaper");
        char *argv[] = {a0.data(), a1.data()};
        Options o = parseOptions(2, argv);
        QVERIFY(o.valid);
        QVERIFY(o.noWallpaper);
        QCOMPARE(o.smokeAutoUnlockMs, -1);
    }
    void unknownOptionFails()
    {
        QByteArray a0("woodland-dde-lock"), a1("--wat");
        char *argv[] = {a0.data(), a1.data()};
        QVERIFY(!parseOptions(2, argv).valid);
    }
};
QTEST_GUILESS_MAIN(OptionsTest)
#include "test_options.moc"
```

预期失败：`options.h` 不存在。测试目标链接 `Qt6::Core Qt6::Test`，加入 `src/app/options.cpp`。

- [ ] **步骤 2：实现参数与帮助**

```cpp
// options.h
#pragma once
#include <QString>
struct Options {
    bool valid = true;
    bool noWallpaper = false;
    int smokeAutoUnlockMs = -1;
    QString error;
};
Options parseOptions(int argc, char **argv);
```

实现要求：只接受 `--no-wallpaper`、`--smoke-auto-unlock-ms=<1..60000>`、`--help`；帮助明确写“透明模式要求合成器在锁屏下方提供壁纸，否则可能透出桌面内容”；未知参数或超时越界设置 `valid=false` 与可读 `error`。`--smoke-auto-unlock-ms` 仅用于 smoke，不需要密码。

- [ ] **步骤 3：运行测试并提交**

```bash
cmake --build build -j && ctest --test-dir build -R options --output-on-failure
git add CMakeLists.txt src/app/options.* tests/unit/test_options.cpp
git commit -m "feat: add explicit transparent-wallpaper option"
```

---

### 任务 3：记录准确 D-Bus 契约与认证枚举

**文件：**
- 创建：`docs/reference-dbus.md`
- 创建：`src/backends/authtypes.h`
- 创建：`tests/unit/test_authtypes.cpp`

- [ ] **步骤 1：写失败测试，锁定协议数值**

```cpp
#include "../../src/backends/authtypes.h"
#include <QtTest>
class AuthTypesTest : public QObject
{
    Q_OBJECT
private slots:
    void valuesMatchDde()
    {
        QCOMPARE(int(AuthType::Password), 1);
        QCOMPARE(int(AuthType::Fingerprint), 2);
        QCOMPARE(int(AuthType::All), -1);
        QCOMPARE(int(AppType::Lock), 2);
        QCOMPARE(int(AuthState::Success), 0);
        QCOMPARE(int(AuthState::Failure), 1);
        QCOMPARE(int(AuthState::Started), 8);
    }
};
QTEST_GUILESS_MAIN(AuthTypesTest)
#include "test_authtypes.moc"
```

- [ ] **步骤 2：实现强类型枚举**

```cpp
#pragma once
enum class AuthType : int {
    None=0, Password=1<<0, Fingerprint=1<<1, Face=1<<2,
    ActiveDirectory=1<<3, Ukey=1<<4, FingerVein=1<<5,
    Iris=1<<6, Passkey=1<<7, Pattern=1<<8,
    PAM=1<<29, Custom=1<<30, All=-1
};
enum class AppType : int { None=0, Login=1, Lock=2 };
enum class AuthState : int {
    None=-1, Success, Failure, Cancel, Timeout, Error, Verify,
    Exception, Prompt, Started, Ended, Locked, Recover, Unlocked,
    Unknown, VerifyCode
};
```

- [ ] **步骤 3：写 D-Bus 契约文档并提交**

`docs/reference-dbus.md` 从 XML 原样列出：

```text
org.deepin.dde.Authenticate1 /org/deepin/dde/Authenticate1
  SupportedFlags:i, Authenticate(s username,i flags,i appType)->s path
org.deepin.dde.Authenticate1.Session <Authenticate 返回的路径>
  Start(i flags,i timeout)->i, End(i flags)->i, Quit(),
  SetTokenByFD(i flags,h fd), Status(i flag,i state,s msg)
org.deepin.dde.SessionManager1 /org/deepin/dde/SessionManager1
  CanShutdown/CanReboot/CanSuspend/CanHibernate/CanLogout()->b
  RequestShutdown/RequestReboot/RequestSuspend/RequestHibernate/RequestLogout()
org.deepin.dde.Accounts1 /org/deepin/dde/Accounts1
  UserList:as, FindUserById(s)->s, FindUserByName(s)->s
org.deepin.dde.Accounts1.User <用户对象路径>
  UserName:s Uid:s FullName:s IconFile:s NoPasswdLogin:b
  DesktopBackgrounds:as GreeterBackground:s
org.deepin.dde.Logined /org/deepin/dde/Logined
  UserList:s（JSON）
```

明确禁止 `SessionManager1.SetLocked`，禁止 `xset dpms force on`。提交测试与文档。

```bash
cmake --build build -j && ctest --test-dir build -R authtypes --output-on-failure
git add docs/reference-dbus.md src/backends/authtypes.h tests/unit/test_authtypes.cpp CMakeLists.txt
git commit -m "docs: pin DDE authentication and service contracts"
```

---

### 任务 4：私有 D-Bus fake service 基础设施

**文件：**
- 创建：`tests/fakes/privatebus.{h,cpp}`
- 创建：`tests/fakes/fakeauthenticate.{h,cpp}`
- 创建：`tests/unit/test_privatebus.cpp`
- 修改：`CMakeLists.txt`

- [ ] **步骤 1：写失败测试**

测试启动 `dbus-daemon --session --print-address=1 --nofork`，`PrivateBus::start()` 返回地址与 PID；随后 `QDBusConnection::connectToBus(address, "test")` 必须 connected。fake 提供：

```cpp
struct FakeAuthCall {
    QString method;
    QVariantList arguments;
};
class FakeAuthenticate : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.dde.Authenticate1")
public:
    explicit FakeAuthenticate(const QDBusConnection &bus);
    QList<FakeAuthCall> calls;
    int supportedFlags = 1;
    QString nextPassword = "correct";
    QString ownerName;
public slots:
    int SupportedFlags() const { return supportedFlags; }
    QString Authenticate(const QString &user, int flags, int appType);
    // 动态注册 /org/deepin/dde/Authenticate1/Session/1 的 Session 对象
signals:
    void statusRequested(int flag, int state, const QString &message);
};
```

实际 fake 必须把属性通过 `QDBusConnection::registerObject(..., ExportAllProperties|ExportAllSlots|ExportAllSignals)` 导出。`Authenticate` 记录用户名、flags、`appType==2`，返回 `/org/deepin/dde/Authenticate1/Session/1`；Session 对象记录 `Start/End/Quit/SetTokenByFD`，收到 fd 后读取至 EOF 并保存在 fake 内供测试比对。

- [ ] **步骤 2：实现 bus 生命周期**

`PrivateBus` 用 `QProcess` 启动 dbus-daemon，读首行地址，用环境变量覆盖构造函数传入的 `QProcessEnvironment`；析构先 terminate，2 秒未退再 kill，并 wait。没有 `dbus-daemon` 时测试 `QSKIP`，CI 必须安装 `dbus-daemon` 使测试不跳过。

- [ ] **步骤 3：验证 fake 与真实 D-Bus 类型互操作**

测试调用 `Authenticate("alice", 1, 2)`，断言 fake 记录 path 与 appType；调用 `Start(1,-1)`，断言 Session 收到调用。实现 Qt 对 `QDBusUnixFileDescriptor` 的读取与 close，测试发送 `"secret"` 后 fake 读到相同字节。

- [ ] **步骤 4：运行并提交**

```bash
cmake --build build -j && ctest --test-dir build -R privatebus --output-on-failure
git add CMakeLists.txt tests/fakes tests/unit/test_privatebus.cpp
git commit -m "test: add private DDE D-Bus service fakes"
```

---

### 任务 5：Authenticate1 会话创建与 owner 绑定

**文件：**
- 创建：`src/backends/authbackend.{h,cpp}`
- 创建：`tests/unit/test_authbackend.cpp`
- 修改：`CMakeLists.txt`

- [ ] **步骤 1：写失败测试**

测试用 fake bus 构造 `AuthBackend bus, "alice"`，调用 `createSession()`，验证：

```cpp
QVERIFY(backend.createSession());
QCOMPARE(fake.lastUser, QString("alice"));
QCOMPARE(fake.lastFlags, 1);
QCOMPARE(fake.lastAppType, 2);
QCOMPARE(backend.sessionPath(), QString("/org/deepin/dde/Authenticate1/Session/1"));
QCOMPARE(backend.sessionService(), fake.ownerName); // 唯一名，不是 well-known 名
QVERIFY(backend.start(AuthType::Password));
```

无 `Authenticate1` owner 时，`createSession()` 返回 false，发出 `unavailableChanged(true)`，不崩溃。

- [ ] **步骤 2：定义稳定后端接口**

```cpp
class AuthBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool unavailable READ unavailable NOTIFY unavailableChanged)
    Q_PROPERTY(bool authenticated READ authenticated NOTIFY authenticatedChanged)
public:
    AuthBackend(QDBusConnection bus, QString username, QObject *parent=nullptr);
    bool createSession();
    bool start(AuthType type);
    Q_INVOKABLE void submitPassword(const QString &password);
    Q_INVOKABLE void cancel();
    QString sessionPath() const;
    QString sessionService() const;
    QString statusText() const;
    bool busy() const;
    bool unavailable() const;
    bool authenticated() const;
signals:
    void statusTextChanged();
    void busyChanged();
    void unavailableChanged(bool unavailable);
    void authenticatedChanged();
    void unlockRequested();
    void statusReceived(int type, int state, const QString &message);
};
```

实现同步 `serviceOwner()` 获取唯一名，`Authenticate` 异步调用；返回 path 必须以 `/` 开头。将 `QDBusInterface` 绑定到唯一 owner，而不是固定 well-known service。`SupportedFlags` 是创建 flags 的唯一来源。注册 `Status` 到 `onStatus(int,int,QString)`。

- [ ] **步骤 3：验证 owner 改变重建**

fake 注销再注册服务，后端收到 owner 改变后将旧 session 置无效并允许再次 `createSession()`；旧对象迟到的 `Status` 必须被 `QPointer`/session generation 丢弃。测试先创建 generation 1，再重建 generation 2，手动触发旧 fake 的 `Status(AT_All, AS_Success)`，断言没有 `unlockRequested`。

- [ ] **步骤 4：运行并提交**

```bash
cmake --build build -j && ctest --test-dir build -R authbackend --output-on-failure
git add src/backends/authbackend.* tests/unit/test_authbackend.cpp CMakeLists.txt
git commit -m "feat: bind authentication sessions to daemon owner"
```

---

### 任务 6：口令 FD、单因/多因状态与密码清理

**文件：**
- 修改：`src/backends/authbackend.{h,cpp}`
- 创建：`src/backends/securetoken.{h,cpp}`
- 修改：`tests/unit/test_authbackend.cpp`

- [ ] **步骤 1：写失败测试**

测试 `submitPassword("correct")` 后 fake 的 Session 收到：

```text
Start(AT_Password, -1)
SetTokenByFD(AT_Password, fd)，fd 内容恰为 UTF-8 的 correct
```

口令 buffer 使用 `QByteArray password.toUtf8()`，写 pipe 后 `explicit_bzero`。pipe 用 `pipe2(O_CLOEXEC)`，write end 写完关闭，D-Bus 调用返回后 close read fd；短写、EPIPE 与 pipe 创建失败都发 `statusTextChanged` 并保持锁屏。不能记录口令日志。

状态测试：

| 输入 | 预期 |
| --- | --- |
| `(Password, Success)`，IsMFA=false | `unlockRequested` 一次、busy=false |
| `(All, Success)`，IsMFA=true | `unlockRequested` 一次 |
| `(Password, Success)`，IsMFA=true | 不请求解锁，继续等待 All |
| `(Password, Failure)` | 不清 session，busy=false，状态文本为 fake 消息，允许重试 |
| `(Password, Locked/Timeout/Error)` | 不请求解锁，状态文本更新，允许重新 start |
| 重复 Success | 只发一次 `unlockRequested` |

- [ ] **步骤 2：实现最少状态机**

仅实现表中单因成功、多因最终 All 成功、失败可重试与幂等成功。其他生物因子的 `Prompt/Started/Recover/Unlocked/VerifyCode` 原样发 `statusReceived` 并展示 `Prompt`/`message`，不实现自动重试、xset、序列化 MFA 或密码过期修改。

`SecureToken` 提供 `writeTokenFd(const QString&, QString *error) -> int` 与 `wipe(QByteArray&)`；fd 所有权在函数文档中写明：成功时调用者取得 read fd，失败返回 -1。`AuthBackend::submitPassword` 在异步调用和取消路径都清理 payload。`cancel()` 调 `End(AT_All)` 后 `Quit()`；成功路径只 Quit，不发 `SetLocked(false)`。

- [ ] **步骤 3：验证取消与错误路径**

测试调用 `submitPassword` 后立即 `cancel()`，随后 fake 发迟到的 Success，不得解锁。空 bus、fd 写失败、SetTokenByFD D-Bus error 都不得使进程退出或解锁。

- [ ] **步骤 4：运行并提交**

```bash
cmake --build build -j && ctest --test-dir build -R 'authbackend|securetoken' --output-on-failure
git add src/backends/authbackend.* src/backends/securetoken.* tests/unit/test_authbackend.cpp CMakeLists.txt
git commit -m "feat: implement FD-based DDE password authentication"
```

---

### 任务 7：SessionManager1 电源后端

**文件：**
- 创建：`src/backends/powerbackend.{h,cpp}`
- 创建：`tests/fakes/fakesessionmanager.{h,cpp}`
- 创建：`tests/unit/test_powerbackend.cpp`

- [ ] **步骤 1：写失败测试**

```cpp
PowerBackend power(bus);
QVERIFY(power.refresh());
QCOMPARE(power.canShutdown(), true);
QCOMPARE(power.canReboot(), false);
power.request(PowerBackend::Shutdown);
QCOMPARE(fake.calls.last().method, QString("RequestShutdown"));
power.request(PowerBackend::Reboot); // CanReboot=false
QCOMPARE(fake.calls.size(), 1);
QVERIFY(!power.available()); // 服务不存在时单独构造另一个 backend 验证
```

五个 enum 值 `Shutdown/Reboot/Suspend/Hibernate/Logout` 必须分别精确映射 `RequestShutdown/RequestReboot/RequestSuspend/RequestHibernate/RequestLogout`。

- [ ] **步骤 2：实现后端**

```cpp
class PowerBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool canShutdown READ canShutdown NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canReboot READ canReboot NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canSuspend READ canSuspend NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canHibernate READ canHibernate NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canLogout READ canLogout NOTIFY capabilitiesChanged)
public:
    enum Action { Shutdown, Reboot, Suspend, Hibernate, Logout };
    Q_ENUM(Action)
    explicit PowerBackend(QDBusConnection bus, QObject *parent=nullptr);
    bool refresh();
    Q_INVOKABLE void request(Action action);
    // getters 与 available/capabilitiesChanged/actionFailed(QString)
};
```

使用 session bus 的 well-known service，因为 dde-lock 的 SessionManager1 proxy 也如此。`refresh()` 并发查询五个 Can 方法；任一失败只把该能力设 false，服务完全不存在才 available=false。动作异步调用并记录方法名，不调用 SetLocked。

- [ ] **步骤 3：验证全部动作与失败路径并提交**

为五个动作各做一次 fake 调用断言；D-Bus error 发 `actionFailed`，不得退出应用。运行测试后 commit。

```bash
git add src/backends/powerbackend.* tests/fakes/fakesessionmanager.* tests/unit/test_powerbackend.cpp CMakeLists.txt
git commit -m "feat: add DDE session power controls"
```

---

### 任务 8：账户列表、登录状态与 dde-switchtogreeter

**文件：**
- 创建：`src/backends/userbackend.{h,cpp}`
- 创建：`tests/fakes/fakeaccounts.{h,cpp}`
- 创建：`tests/unit/test_userbackend.cpp`

- [ ] **步骤 1：写失败测试**

fake Accounts `UserList` 返回两个对象路径，每个 User 提供 `UserName/Uid/FullName/IconFile/NoPasswdLogin`。fake Logined `UserList` 返回 dde-lock 实际使用的 JSON：

```json
{"LoggedInUsers":[{"Uid":1000,"Display":":0"}]}
```

后端读取后，QML model 的角色必须含 `name/uid/displayName/icon/loggedIn/current/noPassword`。过滤 `SystemAccount=true` 的用户，只读属性；找不到 Accounts 时 model 只有 `getpwuid(getuid())` 的当前用户且 `available=false`。

- [ ] **步骤 2：定义并实现 model**

```cpp
class UserBackend : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
public:
    enum Role { NameRole=Qt::UserRole+1, UidRole, DisplayNameRole,
                IconRole, LoggedInRole, CurrentRole, NoPasswordRole };
    explicit UserBackend(QDBusConnection bus, QObject *parent=nullptr);
    int rowCount(const QModelIndex &parent={}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int,QByteArray> roleNames() const override;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool switchToUser(const QString &name);
    Q_INVOKABLE QString currentUserName() const;
    Q_INVOKABLE QString userObjectPath(const QString &name) const;
signals:
    void availableChanged();
    void switchFailed(const QString &message);
};
```

`refresh()` 先取 Accounts UserList，再逐用户取属性，最后取 Logined JSON，用 `QJsonDocument` 解析 `LoggedInUsers[].Uid`，无效 JSON 记警告但不丢账户列表。`current` 按 `getuid()` 比较，不使用 `$USER`。

- [ ] **步骤 3：切换用户进程测试**

实现 `QProcess::startDetached("dde-switchtogreeter", {name})`，找不到可执行文件时发 `switchFailed("dde-switchtogreeter unavailable")`。测试通过可注入 `switchProgram` 指向临时 shell 脚本：

```sh
#!/bin/sh
printf '%s\n' "$@" > "$SWITCH_CAPTURE"
```

断言只传用户名，不启动 `dde-lock`、`loginctl` 或合成器命令。首版不做 logind ActivateSession fallback，避免选错非活跃 wayland session。

- [ ] **步骤 4：验证并提交**

```bash
cmake --build build -j && ctest --test-dir build -R userbackend --output-on-failure
git add src/backends/userbackend.* tests/fakes/fakeaccounts.* tests/unit/test_userbackend.cpp CMakeLists.txt
git commit -m "feat: add DDE account list and user switching"
```

---

### 任务 9：Accounts 壁纸与安全回退

**文件：**
- 创建：`src/backends/wallpaperbackend.{h,cpp}`
- 修改：`tests/fakes/fakeaccounts.{h,cpp}`
- 创建：`tests/unit/test_wallpaperbackend.cpp`

- [ ] **步骤 1：写失败测试**

```cpp
WallpaperBackend disabled(bus, true, userBackend);
QCOMPARE(disabled.source(), QUrl());
QCOMPARE(disabled.transparent(), true);
QCOMPARE(fake.userPropertyReads, 0);
WallpaperBackend desktop(bus, false, userBackend);
QCOMPARE(desktop.source(), QUrl::fromLocalFile("/tmp/a.png"));
QCOMPARE(desktop.transparent(), false);
```

覆盖：`DesktopBackgrounds[0]` 优先于 `GreeterBackground`；`file:///tmp/a.png` 转为本地文件 URL；空数组回退 Greeter；两项为空返回空 source 且 `transparent=false`（QML 显示不透明 `#111827`）；D-Bus 错误也保持不透明；`--no-wallpaper` 绝不读取 User 属性。

- [ ] **步骤 2：实现后端**

```cpp
class WallpaperBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source NOTIFY sourceChanged)
    Q_PROPERTY(bool transparent READ transparent CONSTANT)
public:
    WallpaperBackend(QDBusConnection bus, bool noWallpaper,
                     UserBackend *users, QObject *parent=nullptr);
    Q_INVOKABLE void reload();
    QUrl source() const;
    bool transparent() const;
signals:
    void sourceChanged();
};
```

通过 `UserBackend::currentUserName()` + `FindUserByName` 取对象路径。归一化规则：绝对路径转 `QUrl::fromLocalFile`；已有 `file:` scheme 保留本地 URL；其他 URI 或相对路径拒绝并回退纯色。客户端不做 dim/blur。

- [ ] **步骤 3：验证并提交**

```bash
cmake --build build -j && ctest --test-dir build -R wallpaperbackend --output-on-failure
git add src/backends/wallpaperbackend.* tests/fakes/fakeaccounts.* tests/unit/test_wallpaperbackend.cpp CMakeLists.txt
git commit -m "feat: load DDE wallpaper with opaque fallback"
```

---

### 任务 10：锁生命周期与可观测 JSON

**文件：**
- 创建：`src/app/lockcontroller.{h,cpp}`
- 修改：`src/app/main.cpp`
- 修改：`CMakeLists.txt`
- 创建：`tests/unit/test_lockcontroller.cpp`

- [ ] **步骤 1：写失败测试**

`LockController` 注入 `QAbstractItemModel*` users、`AuthBackend*` auth、`PowerBackend*` power 与回调 `std::function<void(bool)> setLocked`、`std::function<void(int)> quit`。测试：

```cpp
emit auth->unlockRequested();
QCOMPARE(lockCalls, QList<bool>{false});
QCOMPARE(quitCode, 0);
QCOMPARE(reportedEvents, QStringList{"unlocked"});
emit auth->unlockRequested();
QCOMPARE(lockCalls.size(), 1); // 幂等
```

失败认证不得设置 locked=false 或退出。`finished` 回调只输出 `{"event":"lock-finished"}` 并以 1 退出（客户端不再发密码 UI）。

- [ ] **步骤 2：实现接口**

```cpp
class LockController : public QObject
{
    Q_OBJECT
public:
    using LockSetter = std::function<void(bool)>;
    using Quitter = std::function<void(int)>;
    LockController(AuthBackend*, LockSetter, Quitter, QObject *parent=nullptr);
    void protocolLocked();
    void protocolFinished();
    bool unlockStarted() const;
signals:
    void diagnostic(const QString &jsonLine);
};
```

`protocolLocked()` 输出 `{"event":"locked"}`；认证成功只调用一次 `setLocked(false)`，输出 `{"event":"unlocked"}` 后 quit(0)。通过 `ExtSessionLockV1Qt::Command::requestLock/requestUnlock` 连接协议事件；不要根据 Q_PROPERTY locked=true 宣称服务端已经锁上。

- [ ] **步骤 3：main 装配**

main 创建后端并暴露为 QML context property：`authBackend/powerBackend/userBackend/wallpaperBackend/appOptions`。加载 `qrc:/qt/qml/WoodlandDdeLock/qml/Main.qml`。QML 的 `WlSessionLock.onLockStateChanged` 只驱动本地视觉状态，退出只由 `LockController` 负责。

- [ ] **步骤 4：运行并提交**

```bash
cmake --build build -j && ctest --test-dir build -R lockcontroller --output-on-failure
git add src/app/main.cpp src/app/lockcontroller.* tests/unit/test_lockcontroller.cpp CMakeLists.txt
git commit -m "feat: centralize protocol lock lifecycle"
```

---

### 任务 11：QML 锁屏界面与多输出路由

**文件：**
- 创建：`src/qml/Main.qml`
- 创建：`src/qml/LockScreen.qml`
- 创建：`src/qml/LockView.qml`
- 创建：`src/qml/ShutdownView.qml`
- 创建：`src/qml/UserList.qml`
- 创建：`src/qml/qmldir`
- 修改：`CMakeLists.txt`
- 创建：`tests/unit/test_qml.cpp`

- [ ] **步骤 1：先写 QML 组件测试**

用 `QQmlComponent` 在 offscreen 模式创建 `LockView`，注入测试 backend；设置 `objectName: "passwordInput"`，模拟 `QTest::keyClicks(input, "bad")` 与 Return，断言 `authBackend.submitPassword("bad")`；清空输入后 `text==""`。电源菜单 `powerShutdown` 按钮点击只调 `request(Shutdown)`；用户项点击调 `switchToUser(name)`。

- [ ] **步骤 2：实现 Main 与每输出根组件**

```qml
// Main.qml 的结构
import QtQuick
import WayCrate.SessionLock
WlSessionLock {
    id: sessionLock
    LockScreen {
        lock: sessionLock
    }
}
```

`LockScreen.qml` 根为 `WlSessionLockSurface`，内容背景：

```qml
Rectangle { anchors.fill: parent; color: wallpaperBackend.transparent ? "transparent" : "#111827" }
Image {
    anchors.fill: parent
    source: wallpaperBackend.source
    visible: !wallpaperBackend.transparent && source.toString() !== ""
    fillMode: Image.PreserveAspectCrop
    asynchronous: true
}
```

无 dim/blur。默认不透明回退即使图像加载失败也保留。

- [ ] **步骤 3：实现交互与多输出策略**

`LockView` 含 `Timer` 每秒更新时间、当前用户头像/全名、密码框、busy/unavailable/statusText、登录按钮、关机入口和用户入口。认证成功由 C++ 控制；QML 不直接退出。

采用单一明确策略：每个输出都显示时间与背景；**交互密码框和菜单只在光标所在 `QScreen` 的 surface 显示**。任务 1 的子模块补丁给 `WlSessionLockSurface` 增加 `Q_PROPERTY(QScreen* screen READ screen CONSTANT)`，`setScreen()` 保存并返回该指针。新建 `src/app/screencontroller.{h,cpp}`：

```cpp
class ScreenController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString activeScreenName READ activeScreenName NOTIFY activeScreenNameChanged)
public:
    Q_INVOKABLE bool isInteractive(QScreen *surfaceScreen) const;
    QString activeScreenName() const;
    void updateFromCursor();
signals:
    void activeScreenNameChanged();
};
```

`updateFromCursor()` 使用 `QGuiApplication::screenAt(QCursor::pos())`；返回空时保持上一次有效屏幕，第一次为空时用 primaryScreen。连接 `QGuiApplication::screenAdded/screenRemoved` 与 100ms 的轻量 `QTimer`（headless 无真实 pointer motion 时也可测试）。`LockScreen.qml` 绑定 `interactive: screenController.isInteractive(screen)`，非交互输出仅渲染时间/背景，不创建密码输入；所有输出共用一个 C++ `menuState`（`none/power/users`），避免同时打开两个菜单。双输出断言：移动 `QCursor::setPos()` 后只有一个交互 surface，拔掉该屏幕后自动选择剩余屏幕。

- [ ] **步骤 4：实现 ShutdownView/UserList 并提交**

ShutdownView 五个按钮与 `can*` 一一绑定，全部 false 时隐藏入口。UserList 使用 userBackend model，点击确认后调用 `switchToUser`，不先解锁；切换失败在菜单内显示文本。不把 layer-shell 或普通 Window 用作菜单容器。

```bash
cmake --build build -j && ctest --test-dir build -R qml --output-on-failure
git add CMakeLists.txt src/qml tests/unit/test_qml.cpp
git commit -m "feat: add QML lock, power, and user views"
```

---

### 任务 12：headless woodland 真实协议集成

**文件：**
- 创建：`tests/smoke/run_lock_smoke.sh`
- 创建：`tests/smoke/lib.sh`
- 修改：`CMakeLists.txt`

- [ ] **步骤 1：先写会失败的 smoke 测试**

脚本参数：`<woodland> <wctl> <woodland-dde-lock>`；缺一个二进制返回 125（环境缺失），已存在但功能失败返回 1。创建独立 `XDG_RUNTIME_DIR`，启动：

```sh
WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_HEADLESS_OUTPUTS=1 \
WOODLAND_SHORTCUTD=off "$WOODLAND" --trace >"$SMOKE_LOG" 2>&1 &
```

等待 wayland 与 wctl socket，启动：

```sh
WAYLAND_DISPLAY="$WAYLAND_DISPLAY" "$CLIENT" --smoke-auto-unlock-ms=500 >"$CLIENT_LOG" 2>&1 &
```

预期此时客户端没有实现自动解锁，测试 FAIL。每步日志、get_tree、get_focus、dump_scene、self_check 保存到 `build/smoke/lock/`；trap 清两个进程与 runtime dir。

- [ ] **步骤 2：实现测试专用自动解锁路径**

在 main 中，仅当 `--smoke-auto-unlock-ms=N` 时：

```cpp
QTimer::singleShot(options.smokeAutoUnlockMs, &controller, [&controller] {
    controller.unlockForSmoke();
});
```

`unlockForSmoke()` 复用正式 `unlockRequested` 的同一幂等入口，但不伪造 DDE Success。输出 JSON 带 `"reason":"smoke-timer"`，文档说明此参数只用于协议测试。

- [ ] **步骤 3：断言握手与退出**

轮询客户端日志，直到 `{"event":"locked"}`；然后 `get_focus` 的 keyboard 焦点应不再指向普通 view，且 `get_tree` 不新增 view。自动解锁后客户端 5 秒内退出 0，日志含 `{"event":"unlocked"}`，wctl `self_check` 的 `.ok==true`。运行第二实例再次锁定/解锁，验证可重复。

- [ ] **步骤 4：验证失败与成功并提交**

先在未实现时运行确认 FAIL，再实现并确认 PASS：

```bash
ctest --test-dir build -R woodland-lock-smoke --output-on-failure
git add src/app tests/smoke CMakeLists.txt
git commit -m "test: verify real woodland session-lock handshake"
```

---

### 任务 13：私有 D-Bus 端到端认证与透明模式 smoke

**文件：**
- 创建：`tests/fakes/fake_dde_service.cpp`
- 创建：`tests/smoke/run_dde_smoke.sh`
- 修改：`CMakeLists.txt`

- [ ] **步骤 1：写失败场景**

fake service 程序用私有 bus 同时注册 Authenticate1、Accounts1、Logined、SessionManager1，账户 `tester`，密码 `correct`，壁纸为空。脚本接收 `PASS/CORRECT|WRONG|SUCCESS|ACTION|TRANSPARENT` 参数，不人工输入。

客户端需要测试驱动入口。`tests/smoke/qmldriver.{h,cpp}` 是独立库 `woodland-lock-test-driver`，只在 `BUILD_TESTING=ON` 时构建，主程序只有显式环境变量 `WOODLAND_DDE_LOCK_TEST_SCRIPT` 时才链接调用它；发布打包配置 `BUILD_TESTING=OFF`，驱动源码和符号不进入发布二进制。环境变量值是**脚本文件绝对路径**，不是脚本内容。格式：

```text
wait:locked
password:wrong
expect-status:Wrong password
password:correct
expect-event:unlocked
```

main 在 QML 加载完成后把 `QQmlApplicationEngine*` 交给 `QmlDriver::start(path)`；驱动递归查找 `objectName=="passwordInput"`、`loginButton`、`powerShutdown` 和 `LockScreen.interactive`，通过 `QMetaObject::invokeMethod` 设置文本并触发 `accepted/clicked`，不直接调用 AuthBackend。`wait` 使用 5 秒 `QSignalSpy`/QTimer，任何一步失败打印诊断并 `QCoreApplication::exit(2)`。除驱动装配点外，生产代码不读取测试脚本环境变量。

- [ ] **步骤 2：验证认证失败重试和成功**

先 `password:wrong`，fake 发 Failure，断言密码框被清空且进程仍在；再 `password:correct`，fake 读取 fd 验证密码，发 Success；客户端解锁退出 0。fake 日志不得包含口令明文，只记录 fd 字节数。断言未调用 SessionManager1.SetLocked。

- [ ] **步骤 3：验证多因成功与取消**

fake 设置 `IsMFA=true`：先发 Password Success，断言客户端仍运行；再发 All Success，断言只解锁一次。另一个用例在 SetTokenByFD 后 Quit/断开 fake，随后发迟到 Success，断言不退出 0。

- [ ] **步骤 4：验证透明参数、多输出和电源**

默认模式 fake 无壁纸时 QML 背景为 `#111827`；`--no-wallpaper` 时背景 alpha=0，且 fake 的 wallpaper property read count=0。点击 Shutdown 只记录 RequestShutdown，不先解锁，不调用 SetLocked。启动 `WLR_HEADLESS_OUTPUTS=2` 的 woodland，断言客户端创建两个 lock surface 且只有一个 `interactive=true`；将光标移动到另一输出，断言交互输入唯一迁移。运行全部场景后提交：

```bash
ctest --test-dir build -R 'dde-auth-smoke|dde-power-smoke|transparent-smoke' --output-on-failure
git add src tests CMakeLists.txt
git commit -m "test: cover DDE authentication and transparent lock flows"
```

---

### 任务 14：安装、触发配置与完整验收

**文件：**
- 修改：`CMakeLists.txt`
- 修改：`README.md`
- 创建：`docs/testing.md`
- 创建：`data/woodland-dde-lock.desktop`

- [ ] **步骤 1：写安装测试**

配置 staging 安装：

```bash
cmake --install build --prefix "$PWD/build/stage"
test -x build/stage/bin/woodland-dde-lock
test -f build/stage/share/applications/woodland-dde-lock.desktop
```

desktop 内容：

```ini
[Desktop Entry]
Type=Application
Name=Woodland DDE Lock
Exec=woodland-dde-lock
NoDisplay=true
Categories=System;Security;
```

不安装 autostart，不声明 DBus service，不同步 SessionManager1.Locked。

- [ ] **步骤 2：安装运行时与文档**

README 写明依赖、submodule 初始化、构建、手动启动、`Meta+L` 调用 `woodland-dde-lock`，`--no-wallpaper` 的风险与“暗化由 woodland 处理”。`docs/testing.md` 列出 unit/fake bus/headless/DDE 实机验收矩阵，包括双输出、热插拔、重复锁、认证失败、MFA、取消、电源与用户切换。

- [ ] **步骤 3：完整验证**

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
git diff --check
git status --short
```

预期所有测试 PASS；`dbus-daemon`、Qt6 private wayland headers、woodland/wctl 缺失只可在 smoke 中以 125 明确 SKIP，最终报告必须列出 SKIP，不宣称实机电源/用户切换已验证。

- [ ] **步骤 4：提交**

```bash
git add CMakeLists.txt README.md docs/testing.md data/woodland-dde-lock.desktop
git commit -m "build: install lock client and document verification"
```

---

## 自检结果

- **规格覆盖：** ext-session-lock/多输出→任务 1、10-13；认证与 owner/FD/MFA→任务 3-6、13；电源→7、11、13；用户切换→8、11；壁纸与透明→2、9、11、13；错误处理→5-9、12-13；测试与安装→12-14。
- **一致性：** 认证成功统一走 `LockController`；不在 QML 或电源/用户后端中额外 unlock。`SetTokenByFD` 是 snipe 实际接口，计划以它修正规格的旧 `SetToken` 表述。
- **范围限制：** 首版不实现 v20 加密 token、本地 PAM、SessionManager1.Locked、待机/合盖自动锁、logind 用户切换 fallback、客户端壁纸暗化。
