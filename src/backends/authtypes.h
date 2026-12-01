#pragma once

enum class AuthType : int {
    None = 0,
    Password = 1 << 0,
    Fingerprint = 1 << 1,
    Face = 1 << 2,
    ActiveDirectory = 1 << 3,
    Ukey = 1 << 4,
    FingerVein = 1 << 5,
    Iris = 1 << 6,
    Passkey = 1 << 7,
    Pattern = 1 << 8,
    PAM = 1 << 29,
    Custom = 1 << 30,
    All = -1,
};

enum class AppType : int { None = 0, Login = 1, Lock = 2 };

enum class AuthState : int {
    None = -1,
    Success,
    Failure,
    Cancel,
    Timeout,
    Error,
    Verify,
    Exception,
    Prompt,
    Started,
    Ended,
    Locked,
    Recover,
    Unlocked,
    Unknown,
    VerifyCode,
};
