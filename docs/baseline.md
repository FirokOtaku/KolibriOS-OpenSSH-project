# 基线文档（P0-1）

OpenSSH 移植 KolibriOS 的调研基线。上游 submodule 浅克隆在 `third_party/`；摘录见 `tmp/261215 调研基线/`。

## 选定版本与上游

| 组件 | 版本 / 钉死方式 | 路径 | 备注 |
|------|-----------------|------|------|
| OpenSSH Portable | **9.9p2** / tag `V_9_9_P2` / `d76b267` | `third_party/openssh-portable` | `.gitmodules`：`shallow = true` |
| KolibriOS | `main` tip / `330d502` | `third_party/kolibrios` | shallow + **sparse-checkout** |
| 本仓 | 本地 `git init` | 仓库根 | 尚未要求用户 commit |

**钉 9.9p2、暂不跟 10.x：** 文档和踩坑记录更全；自带生成好的 `configure`；算法也够做现代互操作联调。主线跑通后再跟 10.x。`--without-openssl` 在上游仍标 EXPERIMENTAL，正线还是走 LibreSSL/OpenSSL。

**Kolibri sparse 已检出：** `build.txt`、`contrib/sdk/`、`programs/network/`，以及 `programs/{network,macros,proc32,dll,KOSfuncs,…}.inc`。

## 工具链下载

官方说明：`third_party/kolibrios/build.txt`  
FTP 根：http://ftp.kolibrios.org/users/Serge/new/Toolchain/

| 包（Windows 交叉） | URL |
|--------------------|-----|
| 推荐工具链 | http://ftp.kolibrios.org/users/Serge/new/Toolchain/msys-kos32-5.4.0.7z |
| 备选较旧 | `msys-kos32-4.8.5.7z` / `msys-kos32-4.8.2.7z` |
| SDK | http://ftp.kolibrios.org/users/Serge/new/Toolchain/sdk-28-10-16.7z（另有 `sdk-06_12_14.7z`） |

上游要求解压到 `\MinGW\msys\1.0\home\autobuild\tools\win32`，保证 `/home/autobuild/tools/win32/bin/kos32-gcc` 能调用。本机安装建议放 `C:\environments\…`，实际路径记在 `docs/build-env.md`（P0-2）。下载可走本机代理（`AGENTS.md`）。

## 官方 asm SSH（对照，非交付物）

路径：`third_party/kolibrios/programs/network/ssh/`  
版本串：`SSH-2.0-KolibriOS_SSH_0.12`

- **仅出站客户端**；无 listen/accept/sshd。
- KEX：仅 `diffie-hellman-group-exchange-sha256`。
- Host key：广告 `rsa-sha2-512/256`，校验仅 RSA。
- 加密/MAC：`chacha20-poly1305@openssh.com`、AES-256-CTR/CBC + HMAC-SHA2（含 ETM）；压缩仅 `none`。
- 认证：仅密码；通道：session → pty-req → shell（无 exec/SFTP/转发）。
- known_hosts：`/sys/settings/known_hosts.ini`（libini，非 OpenSSH 格式）。
- 依赖：libcrash、network.obj、console、自研 PRNG（`seed.inc`）。

**用途：** VM 上冒烟对照、算法互操作下限参考。不能替代本项目的 OpenSSH `ssh`/`sshd`。

## newlib / SDK API 核实（补全 Plan「硬依赖」核实列）

| 能力 | OpenSSH 期望 | 核实结论 | 证据 / 备注 |
|------|--------------|----------|-------------|
| 进程 fork/exec/wait | 多进程 privsep | **无** libc 实现；有线程(51)、`_ksys_exec` | ftpd 用线程接连接；须弱化/旁路 privsep |
| uid/gid/passwd | 用户认证、privsep 用户 | **无** | ftpd 用 `users.ini`；需静态 passwd 桩 |
| PTY | openpty / 会话 tty | **无** | 官方 ssh 用 console + 协议 pty-req |
| Socket | BSD sockets | **内核有 / libc 无** | syscall **75**；asm `mcall`；无 `sys/socket.h` |
| select/poll | 事件循环 | **无** | 用 syscall 23/40 + `EVM_STACK` 仿真 |
| fcntl 非阻塞 | O_NONBLOCK | **无** 实现（仅头文件宏） | — |
| 文件系统权限 | chmod、密钥文件权限检查 | **部分**（stat 仿真位） | 可能需放宽 OpenSSH 权限检查 |
| 熵 | `/dev/urandom` 或 prngd | **无** 设备；有 `random()` + 官方 seed 混采 | 兼容层必须供 RAND |
| 信号/alarm | SIGCHLD、alarm | **无** 真异步信号 | `_kill_r` → EPERM；需仿真或裁剪 |
| zlib | 压缩 | **有** 源码于 SDK | `contrib/sdk/sources/zlib` |
| OpenSSL API | libcrypto | **无** | 正线移植 LibreSSL；冒烟可用 `--without-openssl` |

**结论：** 不能指望「只链现有 newlib」就编过 OpenSSH；`ports/kos-posix` 是硬前置。

## OpenSSH 9.9p2 裁剪要点

- **privsep 没法用 configure 关掉**；非 root 可跳过 chroot、`--disable-fd-passing`、`--with-sandbox=no`，仍要补丁弱化 fork/monitor。
- 冒烟：`--without-openssl` → ed25519 + curve25519 + chacha20/aes-ctr + hmac-sha2（无 RSA 主机密钥）。
- 默认建议关：PAM、audit、SELinux、Kerberos、PKCS11、security-key、utmp/wtmp、shadow、libedit 等。
- 交叉 `--host` 别写成 `*-*-linux*`，否则会误开 systemd 通知等。

## kos-posix 优先补齐顺序（供 P1-1）

1. syscall 75 → BSD socket C 封装（含 errno / fd 表）
2. select/poll + fcntl 非阻塞（事件 23/40 仿真）
3. 密码学熵（参考 `seed.inc`，别单靠 `random()`）
4. 静态 passwd / uid 桩
5. 线程替代 fork + 编译期禁用 privsep RPC
6. 管道/console 顶替 PTY
7. 信号与定时仿真
8. 权限桩与固定 host key 目录

## 仓库布局（当前）

```text
third_party/kolibrios/          # submodule, shallow + sparse
third_party/openssh-portable/   # submodule, V_9_9_P2
docs/baseline.md                # 本文件
tmp/261215 调研基线/             # SubAgent 摘录
ports/ patches/ scripts/        # 已建空目录，待 P0-2/P1
```

## 验收对照（P0-1）

| 项 | 状态 |
|----|------|
| 选定 OpenSSH 版本 | 9.9p2 / V_9_9_P2 |
| 工具链下载 URL | 见上文 FTP 表 |
| 缺口列表（核实列） | 见上表 |
| 上游在 `third_party/` | 两 submodule 已挂 |
