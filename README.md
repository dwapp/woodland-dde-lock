# woodland-dde-lock

为 [woodland](https://github.com/rewine/woodland) 合成器运行 DDE 桌面环境而设计的专用锁屏客户端。

- 锁屏协议：`ext-session-lock-v1`（经 [qt-session-lock](https://github.com/waycrate/qt-session-lock) 绑定）
- 认证：deepin `org.deepin.dde.Authenticate1` D-Bus
- 电源：dde-session `org.deepin.dde.SessionManager1` D-Bus
- 用户/壁纸：deepin `Accounts1` / `Logined` D-Bus
- 技术栈：CMake + Qt6 + QML

**不追求通用**：仅在 woodland + DDE 环境使用。

## 状态

调研与设计阶段。详见 [设计规格](docs/superpowers/specs/2026-11-30-woodland-dde-lock-design.md)。

## 许可

GPL-3.0-or-later（与 qt-session-lock 一致，待最终确认）。
