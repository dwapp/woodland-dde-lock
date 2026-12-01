# DDE D-Bus contracts

以下接口来自 `reference/dde-session-shell-snipe/xml/snipe/`。

```text
org.deepin.dde.Authenticate1 /org/deepin/dde/Authenticate1 (system bus)
  SupportedFlags:i, FrameworkState:i
  Authenticate(s username, i flags, i appType) -> s path

org.deepin.dde.Authenticate1.Session <Authenticate 返回的路径>
  IsMFA:b, IsFuzzyMFA:b, FactorsInfo:a(iiib), Prompt:s, Username:s, PINLen:i
  Start(i flags, i timeout) -> i state
  End(i flags) -> i failNum
  Quit()
  SetTokenByFD(i flags, h fd)        # snipe/v25 实际口令通道
  Status(i flag, i state, s msg)

org.deepin.dde.SessionManager1 /org/deepin/dde/SessionManager1 (session bus)
  CanShutdown/CanReboot/CanSuspend/CanHibernate/CanLogout() -> b
  RequestShutdown/RequestReboot/RequestSuspend/RequestHibernate/RequestLogout()

org.deepin.dde.Accounts1 /org/deepin/dde/Accounts1 (system bus)
  UserList:as
  FindUserById(s uid) -> s path
  FindUserByName(s username) -> s path

org.deepin.dde.Accounts1.User <用户对象路径>
  UserName:s, Uid:s, FullName:s, IconFile:s
  NoPasswdLogin:b, SystemAccount:b
  DesktopBackgrounds:as, GreeterBackground:s

org.deepin.dde.Logined /org/deepin/dde/Logined (system bus)
  UserList:s（JSON，含 LoggedInUsers[].Uid）
```

- 认证调用绑定返回 session 的 D-Bus 唯一 owner。
- 不调用 `SessionManager1.SetLocked`，不读取 `Locked` 来决定协议锁状态。
- 不调用 `xset dpms force on`。
- 首版不实现 v20 加密 token 或本地 PAM fallback。
