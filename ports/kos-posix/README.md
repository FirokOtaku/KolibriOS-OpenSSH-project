# kos-posix

Minimal POSIX-shaped compatibility layer for porting **OpenSSH 9.9p2** to KolibriOS (syscall 75 sockets + ksys shims).

## Config paths

| Constant | Path |
|----------|------|
| `KOS_PATH_SSH_ROOT` | `/sys/settings/ssh/` |
| `KOS_PATH_SSH_HOST_KEYS` | `/sys/settings/ssh/hostkeys/` |
| `KOS_PATH_SSH_USERS_INI` | `/sys/settings/ssh/users.ini` |
| `KOS_PATH_DEFAULT_SHELL` | `/sys/cmd` |

See `data/users.ini.example` and `include/kos_posix/paths.h`.

## API surface (P1-1)

| Area | Symbols |
|------|---------|
| Sockets | `socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`, `close`, `setsockopt`, `getsockopt` |
| Poll | `select`, `poll`, `fcntl` (`O_NONBLOCK`) |
| Entropy | `kos_entropy_bytes` |
| Users | `getpwnam`, `getpwuid`, `getuid`, `kos_passwd_check` (accounts from `/hd1/1/users.ini`, fallback `/sys/settings/ssh/users.ini`; no built-in accounts) |
| Process | `getpid`, `fork` → `ENOSYS`, `kos_process_spawn_worker` (reserved) |
| PTY | `openpty` / `closepty` (logical handles only) |

## Build / test

```powershell
$env:PATH = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin;$env:PATH"
powershell -ExecutionPolicy Bypass -File scripts\build-tcp-echo.ps1
```

Produces `hello`, `tcp_echo`, and `kos_posix_test` under `tmp\261215 tcp-echo-build\`.

Zlib smoke (P1-2): `scripts/build-deps-smoke.ps1` → `ports/kos-posix/examples/zlib_smoke.c`, link `-lz.dll` from `C:\environments\kos32-sdk\lib`.

## Limits

- No real `fork` or kernel PTY; sshd must use threads/tasks (P2-1) and console/pipe backend (P2-2).
- `select` only understands Kolibri socket fds; uses `KSYS_EVM_STACK` + non-blocking `recv(MSG_PEEK)`.
- `SO_REUSEADDR` and many socket options are still kernel-noops.
- Passwords are stored in plaintext in `users.ini`. If no `users.ini` exists, there are no accounts and both password and public-key logins fail.