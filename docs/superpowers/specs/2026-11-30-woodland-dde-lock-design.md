# woodland-dde-lock 设计规格

- 日期：2026-11-30
- 状态：待用户审查
- 定位：为 woodland 合成器运行 DDE 桌面环境而设计的专用锁屏客户端

---

## 1. 背景与目标

woodland（纯 C + wlroots 的 Wayland 合成器）已完整实现 `ext-session-lock-v1`
服务端（`src/session_lock/session_lock.c`），但不内置锁屏 UI，锁屏客户端由外部
程序承担。本项目的目标是为 woodland + DDE 场景提供一个锁屏客户端，对齐
dde-lock 的核心能力：锁屏密码认证、关机菜单、多用户切换。

**非目标**：本项目**不追求通用**。它只为 woodland + DDE 生态设计，认证走 deepin
`Authenticate1` D-Bus，电源动作走 dde-session 的 `SessionManager1` D-Bus，
壁纸从 deepin `Accounts1` D-Bus 获取。不保证在其他合成器或非 DDE 环境可用。

### 1.1 参考代码

调研阶段已确认并落盘的权威参考源（位于 `~/woodland/reference/`）：

| 参考 | 用途 |
| --- | --- |
| `treeland` | QML 锁屏组件范式（LockView / ShutdownView / PowerList / UserList） |
| `dde-session-shell-snipe`（即 dde-lock 源码） | 认证 / 电源 / 用户 / 壁纸的 D-Bus 接口与时序 |
| `qt-session-lock` | ext-session-lock-v1 的 Qt/QML 客户端绑定 |

---

## 2. 技术选型

| 维度 | 决策 | 理由 |
| --- | --- | --- |
| 语言 / UI | C++（Qt6）+ QML | qt-session-lock 原生即 QML 绑定；treeland 锁屏同为 QML，可对照 |
| 构建 | CMake（独立仓库） | 与 woodland 的 meson 解耦，独立演进 |
| 锁屏协议 | `ext-session-lock-v1`（经 qt-session-lock） | woodland 已实现服务端，客户端复用成熟绑定 |
| 认证 | `org.deepin.dde.Authenticate1` D-Bus | DDE 生态多因子认证（密码/指纹/人脸等） |
| 电源 | `org.deepin.dde.SessionManager1` D-Bus | 与 dde-lock 一致，DDE 生态闭环 |
| 用户列表 | `org.deepin.dde.Accounts1` + `Logined` | DDE 账户体系 |
| 壁纸 | `Accounts1.User` 的 `DesktopBackgrounds`/`GreeterBackground` | 默认从 D-Bus 取；可经启动参数关闭 |
| 锁定状态 | 只信 `ext-session-lock-v1` 协议 | 见 §5.1 |

---

## 3. 关键设计决策

### 3.1 锁定状态：只信协议

woodland 的锁定态由 `ext-session-lock-v1` 协议维护（`session_lock->locked`），
而 DDE 的 `SessionManager1.Locked` 是另一套独立状态。本项目**只以协议状态为
准**：进入锁定（收到 `locked` 事件）即视为锁定，认证成功后调用
`unlock_and_destroy()` 释放锁并退出进程。**不调用** `SessionManager1.SetLocked`，
不读取其 `Locked` 属性。

影响：DDE 生态中依赖 `SessionManager1.Locked` 来判定锁定状态的组件（如 dock
电源菜单）可能与本客户端状态不一致。这是**有意的取舍**——本客户端不承担
DDE 会话状态同步职责，避免在协议状态与 D-Bus 状态之间引入易错的双写。

### 3.2 电源动作：走 dde-session

关机/重启/待机/休眠/注销统一走 `org.deepin.dde.SessionManager1`：

| 动作 | 方法 |
| --- | --- |
| 关机 | `RequestShutdown()` |
| 重启 | `RequestReboot()` |
| 待机 | `RequestSuspend()` |
| 休眠 | `RequestHibernate()` |
| 注销 | `RequestLogout()` |

能力判断走 `CanShutdown()` / `CanReboot()` / `CanSuspend()` /
`CanHibernate()` / `CanLogout()`，返回 false 时对应按钮置灰或隐藏。

### 3.3 壁纸：默认 D-Bus 获取，可经参数关闭

**默认行为**：从 `org.deepin.dde.Accounts1.User` 读取
`DesktopBackgrounds`（数组，取第一项）或 `GreeterBackground` 作为锁屏背景，
QML 加载并渲染不透明背景（可选模糊）。

**启动参数 `--no-wallpaper`**：不获取壁纸，且背景设为**透明**。此模式用于
"仿 treeland"场景——由 compositor 侧（woodland wallpaper 层）在锁屏表面下方
提供壁纸，客户端只画锁屏 UI 本身。**壁纸的暗化（dim）由合成器侧处理**，
客户端不做暗化。

**安全警示**：透明模式下若 compositor 侧没有壁纸层，锁屏表面将是透明的，
桌面内容会透过锁屏显示，构成安全风险。因此：

- 该参数必须显式传入才生效，默认永远不透明；
- 文档与 `--help` 中明确标注此风险；
- 客户端不尝试探测 compositor 是否真的提供了壁纸（探测不可靠），责任在
  调用方（锁屏触发脚本）正确传递参数。

### 3.4 触发方式：按需 exec 一次性进程

与 swaylock 同模式：由快捷键（woodland shortcutd 的 `Meta+L` 候选命令）或
其他机制直接 `exec` 本客户端。进程启动后连接 Wayland、创建 lock、显示锁屏、
认证成功后 `unlock_and_destroy()` 并退出。不常驻，不注册 systemd user
service，不监听 logind 的 `Lock`/`PrepareForSleep` 信号。

后果：电源键 / 合盖 / 待机唤醒等系统事件触发的自动锁屏，需由外部工具
（如独立的 idle 守护进程或 shell 脚本）配合实现，不在本项目范围内。

---

## 4. 架构与组件

```
woodland-dde-lock/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                     # 入口：解析参数、创建 QML 引擎、启动锁
│   ├── backends/
│   │   ├── authbackend.{h,cpp}      # Authenticate1 封装
│   │   ├── powerbackend.{h,cpp}     # SessionManager1 封装
│   │   ├── userbackend.{h,cpp}      # Accounts1 + Logined 封装
│   │   └── wallpaperbackend.{h,cpp} # Accounts1.User 壁纸读取
│   └── qml/
│       ├── LockView.qml             # 时钟/用户名/密码框/多因子提示
│       ├── ShutdownView.qml         # 关机菜单（关机/重启/待机/休眠/注销）
│       └── UserList.qml             # 多用户切换列表
├── third_party/
│   └── qt-session-lock/             # git submodule
└── docs/
```

### 4.1 组件职责

| 组件 | 职责 | 依赖 |
| --- | --- | --- |
| `main` | 参数解析、QML 引擎初始化、把后端暴露给 QML、协调锁生命周期 | 全部后端 + qt-session-lock |
| `AuthBackend` | 管理 Authenticate1 会话：`Authenticate()` → `Session.Start()/SetTokenByFD()`，转发 `Status` 信号 | system D-Bus |
| `PowerBackend` | 电源动作与能力查询 | session D-Bus（SessionManager1） |
| `UserBackend` | 用户列表（含头像、全名、登录态）、多用户切换 | system D-Bus（Accounts1/Logined） |
| `WallpaperBackend` | 按 `--no-wallpaper` 决定是否取壁纸；返回背景源 | system D-Bus（Accounts1.User） |
| `LockView.qml` | 主锁屏视图，聚合用户信息、认证状态、时间 | QML 后端绑定 |
| `ShutdownView.qml` | 关机菜单，按钮按能力显示 | PowerBackend |
| `UserList.qml` | 用户列表与切换入口 | UserBackend |

### 4.2 锁屏生命周期时序

```
main()
  → 解析参数（--no-wallpaper 等）
  → 连接 Wayland display（qt-session-lock 内部）
  → 创建 ext_session_lock_v1（lock()）
  → 收到 locked 事件
  → 每个 output 创建 WlSessionLockSurface，configure 到全屏
  → LockView 渲染进 surface，启动认证 UI
  → 用户输入密码 → AuthBackend 认证
  → 认证成功（AS_Success）
  → ext_session_lock_v1.unlock_and_destroy()
  → 进程退出
```

关机流程：在 lock surface 内弹 ShutdownView（因为 ext-session-lock 期间
layer-shell 会被遮罩，菜单必须画在 lock surface 里）→ 点按钮 → PowerBackend
调 SessionManager1 对应方法。关机前**无需**先解锁（dde-session 会处理）。

### 4.3 多输出

qt-session-lock 的 `WlSessionLock` 自动为每个 `QScreen` 建 surface 并处理
热插拔（`screenAdded`/`screenRemoved`）。**UI 内容**（用户列表、关机菜单）
需要"跟随光标"选一个输出显示——即只在一个 lock surface 上承载交互 UI，
其余 surface 只渲染壁纸/纯色背景。光标所在输出由客户端跟踪（监听指针
位置或使用 `QGuiApplication` 光标屏幕）。

---

## 5. 认证链路细节

### 5.1 Authenticate1 接口与时序

```
org.deepin.dde.Authenticate1（system bus）
  Authenticate(username, authFlags, appType) → session 路径
org.deepin.dde.Authenticate1.Session
  属性: Prompt / FactorsInfo / IsMFA / IsFuzzyMFA / PINLen / Username
  方法: Start(flag, timeout) → state
        SetTokenByFD(flag, fd)        # snipe/v25 用匿名管道传密码
        End(flag) → failNum
        Quit()
  信号: Status(flag, state, msg)      # AS_Success/AS_Failure/...
```

流程：

1. `AuthBackend` 调 `Authenticate(username, authFlags, AppType::Lock)` 拿
   session 路径，其中 `authFlags` 取 `Authenticate1.SupportedFlags`
   （dde-lock 里对应 `GetSupportedMixAuthFlags()`），而非硬编码因子集合。
2. 把 session 对象绑定到**返回它的 daemon owner**（daemon 重启时 owner 变，
   必须重建 session）。
3. `Start(flags, timeout)` 开启认证，收到 `AS_Started`。
4. 用户输密码 → `SetTokenByFD(AT_Password, fd)`（v25 经匿名管道传 fd）。
5. 监听 `Status` 信号：
   - `AS_Success` → 触发解锁流程；
   - `AS_Failure` → 清空密码框，显示失败提示；
   - `AS_Locked`/`AS_VerifyCode`/`AS_Prompt` → 多因子/验证码 UI 切换。
6. 退出前 `End(AT_All)` + `Quit()`。

### 5.2 多因子

`FactorsInfo`（`a(iiib)`）描述可用的认证因子；`Prompt`/`PINLen` 用于指纹/
人脸/Passkey 等的提示。密码是主因子，其他因子作为可选增强。多因子的精确
交互回落行为（如指纹失败后如何切回密码输入）需在实现阶段对照
`reference/dde-session-shell-snipe` 的 `lockworker.cpp` 状态机逐条对齐，
本规格不预先假设其细节。

### 5.3 密码传输安全

v25 版用匿名管道（`pipe2(O_CLOEXEC)`）传密码给 daemon，`SetTokenByFD` 收 fd。
客户端侧密码 buffer 用 `explicit_bzero` 清空。v20 用加密 token（非本项目
目标，若需兼容再议）。

---

## 6. 电源动作细节

| 动作 | 前置能力检查 | 方法 |
| --- | --- | --- |
| 关机 | `CanShutdown()` | `RequestShutdown()` |
| 重启 | `CanReboot()` | `RequestReboot()` |
| 待机 | `CanSuspend()` | `RequestSuspend()` |
| 休眠 | `CanHibernate()` | `RequestHibernate()` |
| 注销 | `CanLogout()` | `RequestLogout()` |

- 能力返回 false 时按钮置灰；所有能力都不可用时隐藏关机入口。
- 注销需确认：若当前用户有未保存工作，dde-session 侧会处理确认流程，客户端
  不重复实现确认对话框（对齐 dde-lock）。

---

## 7. 壁纸细节

- 默认：`Accounts1.User.DesktopBackgrounds`（`as`）取第一项；若空则回退
  `GreeterBackground`；再空则纯色背景（不透明，安全）。
- `--no-wallpaper`：跳过上述读取，背景透明（供 compositor 壁纸透出）。
- 暗化：由**合成器侧**处理，客户端不做暗化。
- 模糊：可选，QML `ShaderEffect` 或 `FastBlur`；默认关闭，作为后续增强。

---

## 8. 错误处理

| 场景 | 处理 |
| --- | --- |
| Wayland 连接失败 | 报错退出（非零码），日志说明 |
| `ext-session-lock` 不支持（非 woodland） | 报错退出，提示"仅支持 woodland" |
| Authenticate1 服务不存在 | 认证 UI 显示错误，禁用输入，不崩溃 |
| 认证 daemon 重启 | 重建 session（owner 变化检测） |
| SessionManager1 不存在 | 关机菜单整体隐藏 |
| Accounts1 不存在 | 用户列表降级为当前登录用户（经 logind 或环境变量） |
| 壁纸读取失败 | 回退纯色背景（安全） |
| 锁屏表面创建失败 | 记日志，跳过该 output（其余 output 仍锁定） |

---

## 9. 测试策略

| 层级 | 内容 |
| --- | --- |
| 单元测试 | 各 Backend 的 D-Bus 参数拼装与状态机（用 mock D-Bus） |
| 集成测试 | headless 下启动 woodland，exec 本客户端，验证锁定/解锁握手 |
| 冒烟测试 | 锁屏显示、密码认证、关机菜单、多用户切换、`--no-wallpaper` 透明模式 |

认证与电源依赖真实 dde-session / dde-daemon，集成测试需在 DDE 环境或 mock
D-Bus 服务下进行。

---

## 10. 遗留问题与调研结论

### 10.1 本轮补充决策

- **qt-session-lock 引入方式**：以 **git submodule** 引入
  `third_party/qt-session-lock`，上游
  `https://github.com/waycrate/qt-session-lock`。
- **壁纸暗化**：`--no-wallpaper` 透明模式下，壁纸暗化（dim）由**合成器侧**
  处理，客户端不做暗化（见 §3.3 / §7）。

### 10.2 dde-switchtogreeter 调研结论

经 `apt-get source dde-session-ui` 获取源码
（`dde-switchtogreeter/src/switchtogreeter.c`）：

- **依赖**：`org.freedesktop.DisplayManager`（lightdm / deepin DDM 提供）+
  `org.freedesktop.login1`。
- **wayland 适配**：源码有 wayland 分支——`getenv("WAYLAND_DISPLAY")` 判断，
  并查 logind session 的 `Type` 属性过滤 wayland session。但核心切换机制
  仍依赖 `org.freedesktop.DisplayManager.Seat` 的
  `SwitchToGreeter`/`SwitchToUser` 方法。
- **对 woodland 的含义**：能否工作取决于系统里是否有 lightdm/DDM 提供
  DisplayManager 接口，而非合成器本身。woodland 不提供该接口，但
  woodland + DDE 场景通常已有 display manager。

### 10.3 遗留待细化

1. 光标所在输出的跟踪：qt-session-lock v2.1.0 没有暴露 surface→QScreen，
   实现时给子模块加最小只读 `screen` 属性，并以 `QCursor::pos()` 选择交互输出。
2. 用户切换落地：优先 `dde-switchtogreeter`（系统已装 dde-session-ui）；首版
   不做 logind ActivateSession fallback，避免激活错误的 Wayland session。
