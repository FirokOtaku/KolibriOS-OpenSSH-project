# OpenSSH 客户端 MVP（P1-3）

交叉构建 OpenSSH **9.9p2** 的 KolibriOS **`ssh`** 客户端。当前默认 **`--without-openssl` 冒烟**（算法面窄，不能对接标准 `sshd` 做完整握手）；正线为 LibreSSL `libcrypto`（P1-2）。

## 构建

### 前置

- 工具链与 SDK：[`docs/build-env.md`](build-env.md)
- `ports/kos-posix/include` 须在 newlib **之前**（脚本已注入）
- **WSL**（bash + make + configure）
- 工作目录：`tmp/261216_openssh-client-build/`（路径勿含空格）

### 一键

```powershell
$env:PATH = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin;$env:PATH"
powershell -ExecutionPolicy Bypass -File scripts\build-openssh.ps1
# 仅重编 ssh（已 configure 过）：
# wsl bash scripts/make-ssh-only.sh
```

底层：

| 脚本 | 作用 |
|------|------|
| `scripts/build-openssh.ps1` | Windows 入口（`wslpath` 调 WSL）、CRLF 修复 |
| `scripts/build-openssh.sh` | configure + `make ssh`；注入 Kolibri `LDFLAGS` / `libkos_posix.a` |
| `scripts/patch-openssh-kolibri.sh` | `config.h` 能力位、`openbsd-compat/Makefile` 裁剪（无 `ranlib`、DNS 桩等） |
| `scripts/make-ssh-only.sh` | 跳过 configure，快速迭代 `ssh` |
| `scripts/kos32-openssh-cc.{sh,cmd}` | autotools 下调用 Windows 版 `kos32-gcc` |

链接标志（与 TCP echo 一致）：`app-dynamic.lds`、`--image-base 0`、`-L` SDK/vendor、`libkos_posix.a`、`-lgcc -lc.dll -ldll`。

### 产物路径（目标）

| 路径 | 说明 |
|------|------|
| `tmp/261216_openssh-client-build/work/ssh` | **目标** Kolibri PE（本回合尚未链出） |
| `tmp/261216_openssh-client-build/work/openbsd-compat/libopenbsd-compat.a` | 已可生成 |
| `tmp/261216_openssh-client-build/logs/make-ssh-live.log` | 最近 `make ssh` 全量日志 |
| `ports/kos-posix/lib/libkos_posix.a` | 扩展后的兼容静态库 |

### 本回合构建状态（2026-12-16）

- **`configure`**：`--without-openssl`、`--without-zlib` 稳定通过。
- **`openbsd-compat`**：`libopenbsd-compat.a` 可归档（`kos32-ranlib` 不存在，Makefile 改为 `true`）。
- **主编译**：大部分 `ssh` 依赖 `.o` 已生成；当前阻塞主要在少数 translation unit（如 `misc.c` 的 `initgroups` / 完整 `wait` 宏组，以及后续 **链接** 阶段未开始）。
- **尚未产出** 可部署的 `work/ssh` PE → **VM 内尚未跑 `ssh`**。

复现阻塞：

```powershell
wsl bash /mnt/i/projects/kolibri-os-openssh-project/scripts/make-ssh-only.sh
# 见 logs/make-ssh-live.log 尾部与 error: 行
```

## kos-posix 本回合增量

- 头文件：`resolv.h`、`sys/ioctl.h`、`sys/mman.h`、`sys/uio.h`、`sys/un.h`、`sys/wait.h`、`syslog.h`、`langinfo.h`、`netinet/tcp.h`、`errno.h`（`include_next` 补洞）等。
- 桩/实现：`stubs/kos_getrrsetbyname.c`、`kos_mman.c`、`kos_uio.c`、`kos_syslog.c`、`kos_langinfo.c`、`kos_waitpid.c`、`kos_kill.c` 等。
- **`patch-openssh-kolibri.sh`**：对齐 Kolibri newlib 已有符号（`arc4random`、`getaddrinfo`…），并删除/替换部分 `openbsd-compat` 对象。

## 加密路径

| 路径 | 用途 |
|------|------|
| **冒烟** `--without-openssl` | 验证兼容层 + 交叉 autotools；**无**现代 RSA/ECDH，不能作为对外 SSH 交付 |
| **正线** LibreSSL | `build-openssh.ps1 -Mode --with-ssl`（需 P1-2 全量 `libcrypto`） |

## 部署与 VM（`ssh` PE 就绪后）

1. 产物目录（建议）：`tmp\261216_openssh-client-build\deploy\`，内含 `ssh`；运行时依赖 guest 的 **`/sys/lib/libc.dll`**。
2. 共享夹：现有 `kosbuild` → `tmp\261215 tcp-echo-build`；可增加第二条指向 `deploy`，或复制进镜像 `/sys/settings/ssh/bin/`。
3. 开机：`VBoxManage startvm KolibriOS --type gui`（VM 磁盘：`I:\vms\KolibriOS`）。
4. **出站测试**（P3-2）：guest 内对 **IPv4 字面量** 宿主机地址执行 `ssh -o StrictHostKeyChecking=no user@x.x.x.x`（`kos_netdb` 尚无 DNS）；宿主机须开标准 `sshd`。

### 本回合 VM 实测

- **未部署 `ssh`**（无 PE）。可先用同共享夹中的 `kos_posix_test` / `tcp_echo` 验证工具链与 `libc.dll`（见 `docs/build-env.md`）。
- 下一收口：`misc.c` / `initgroups` 等剩余编译错误 → 首次链接 → guest 启动烟测 → 可选 LibreSSL 线。

## 相关文档

- [`docs/deps-crypto-zlib.md`](deps-crypto-zlib.md)
- [`ports/kos-posix/README.md`](../ports/kos-posix/README.md)