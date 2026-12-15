# kos-posix (stub)

Minimal KolibriOS socket wrappers for OpenSSH porting. **Not** a POSIX layer.

- Syscalls: kernel function **75** (`socket`…`recv`), see `third_party/kolibrios/programs/network.inc`
- Logging / wait helpers can use `sys/ksys.h` from the Kolibri newlib SDK tree
- Examples in `examples/`; build via `scripts/build-tcp-echo.ps1`

Scope is intentionally small (P0-2 TCP echo). Future work: fuller errno mapping, `select`, file-descriptor `close` integration.