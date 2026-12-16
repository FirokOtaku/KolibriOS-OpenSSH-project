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

### 产物路径

| 路径 | 说明 |
|------|------|
| `tmp/261216_openssh-client-build/work/ssh` | Kolibri PE（~870 KiB，`--without-openssl` 冒烟） |
| `tmp/261216_openssh-client-build/deploy/ssh` | 部署副本 |
| `tmp/261215 tcp-echo-build/ssh` | VBox 共享夹 `kosbuild` 宿主机侧 |
| `tmp/261216_openssh-client-build/logs/make-ssh-live.log` | 最近 `make ssh` 全量日志 |
| `ports/kos-posix/lib/libkos_posix.a` | 扩展后的兼容静态库 |

### 本回合构建状态（2026-12-16）

- **`configure`**：`--without-openssl`、`--without-zlib` 稳定通过。
- **`openbsd-compat`** / **`libssh.a`**：`kos32-ranlib` 不存在 → Makefile `RANLIB=true`；去掉与 `kos-posix` 冲突的 `bsd-poll.o`。
- **链接**：`scripts/kos32-openssh-ld.sh` + `make-ssh-only.sh` 注入 `kos32-ld` / `libkos_posix.a` / `LIBS`；**`make ssh` 成功（RC=0）**。
- **`kos-posix`**：`initgroups`、`grp.h`、`paths.h`、`net/if.h`、链接桩（`arc4random*`、`pipe`/`dup`/`ppoll`、…）、`sockaddr_in.sin_addr` 与 OpenSSH 对齐。

复现：

```powershell
wsl bash /mnt/i/projects/kolibri-os-openssh-project/scripts/make-ssh-only.sh
```

## kos-posix 本回合增量

- 头文件：在上批基础上加 `grp.h`、`paths.h`、`net/if.h`、`dirent.h`；`signal`/`fcntl`/`sys/time.h`/`sys/termios.h`/`poll.h` 补 `SIG_*`、`SEEK_*`、`timercmp`、`TCSADRAIN`、`ppoll` 等。
- 桩/实现：`kos_grp.c`、`kos_openssh_link_stubs.c`、`kos_dirent.c`；`sockaddr_in` 使用 `struct in_addr sin_addr`。
- **`patch-openssh-kolibri.sh`**：`GETPGRP_VOID`、`HAVE_SYS_STAT_H`、`HAVE_PATHS_H`；去掉 `bsd-poll.o`；恢复 `fmt_scaled`/`mktemp` 对象行。
- **`scripts/kos32-openssh-ld.sh`**：WSL 下调用 `kos32-ld.exe` 链 Kolibri PE。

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

- **已部署副本**：`deploy/ssh` 与共享夹 `kosbuild/ssh`（见 `tmp/261216_openssh-client-build/deploy/vm-test-notes.md`）。
- **VM 开机**：`VBoxManage startvm KolibriOS` + framebuffer 截图 `deploy/vm-screenshot.png`（桌面正常）。
- **Guest 内未执行 `ssh`**：宿主机锁屏阻止自动化键鼠；Kolibri 无 Guest Additions。须在 **SHELL** 中手动运行 `/vbox/1/kosbuild/ssh`（或拷到 `/rd/1/`）验证 usage / 是否崩溃。
- **未验证对外握手**（冒烟构建无 OpenSSL/LibreSSL；现代 `sshd` 算法协商预期失败）。
- 下一收口：guest 手动烟测 → P1-2 `--with-ssl` → DNS / `ProxyCommand` 真实现。

## 相关文档

- [`docs/deps-crypto-zlib.md`](deps-crypto-zlib.md)
- [`ports/kos-posix/README.md`](../ports/kos-posix/README.md)

## Debian Linux 云电脑复现（2026-12-16）

在本机 Debian 13 上用 Linux 版 `kos32-gcc` 5.4.0 复现了 P1-3 `--without-openssl` 冒烟：

```bash
source scripts/kos-env.sh
bash scripts/build-openssh-linux.sh
```

| 项 | 值 |
|----|----|
| 产物 | `tmp/261216_openssh-client-build/work/ssh`、`deploy/ssh` |
| 类型 | PE32 executable (Intel i386)，Kolibri 动态链接脚本 `app-dynamic.lds` |
| 大小 | **1053 KiB**（1078751 字节；文档原 Windows 冒烟约 870 KiB） |

环境路径见 [`build-env.md`](build-env.md)「Debian Linux 云电脑」一节。
