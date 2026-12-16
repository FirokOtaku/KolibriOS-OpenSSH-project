# OpenSSH 客户端 MVP（P1-3）

交叉构建 OpenSSH **9.9p2** 的 KolibriOS **`ssh`** 客户端。当前默认走 **`--without-openssl` 冒烟**（验证 OS/兼容层）；与标准 `sshd` 互操作须 **LibreSSL `libcrypto`**（P1-2 全量仍进行中）。

## 构建

### 前置

- 工具链与 SDK：[`docs/build-env.md`](build-env.md)
- `ports/kos-posix` 头文件须在 newlib **之前**（脚本已注入）
- **WSL**（bash + make + configure）
- 临时目录：`tmp/261216_openssh-client-build/`（路径勿含空格）

### 一键（推荐）

```powershell
$env:PATH = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin;$env:PATH"
powershell -ExecutionPolicy Bypass -File scripts\build-openssh.ps1
# 日后 LibreSSL 安装前缀就绪后：
# powershell -ExecutionPolicy Bypass -File scripts\build-openssh.ps1 -Mode --with-ssl
```

底层：`scripts/build-openssh.sh`（WSL）+ `scripts/kos32-openssh-cc.{sh,cmd}`（在 Windows 上跑 `kos32-gcc`，避免 WSL 直接调用 `.exe` 失败）。

### 产物与日志

| 路径 | 说明 |
|------|------|
| `tmp/261216_openssh-client-build/work/` | `configure` 生成树、`config.h`、`Makefile` |
| `tmp/261216_openssh-client-build/logs/configure.log` | 完整 configure 日志 |
| `tmp/261216_openssh-client-build/logs/make-ssh-full.log` | `make ssh` 日志（若已跑到 make） |
| `tmp/261216_openssh-client-build/logs/compile-errors.txt` | 聚合 `error:` / `undefined reference` |
| `ports/kos-posix/lib/libkos_posix.a` | 静态兼容库（链接阶段待接入 Makefile） |

**本回合状态：** `configure` **已成功**（`--without-openssl`、`--without-zlib`）。`make ssh` **未**得到可部署 PE；卡在继续补齐 `kos-posix` 头/桩与 OpenSSH 链接 Kolibri（`app-dynamic.lds` + `-lc.dll` + `libkos_posix.a`）。

## Configure 要点

与 [`scripts/configure-openssh-smoke.sh`](../scripts/configure-openssh-smoke.sh) 一致，并增加：

- `--host=i686-pc-elf`（避免误判为 Linux 宿主）
- 禁用 PAM / SELinux / shadow / zlib（冒烟）/ OpenSSL（冒烟）
- `--with-sandbox=no`、`--with-xauth=no`
- `CONFIG_SITE` / `ac_cv_*` 缓存（交叉 link 探测、Kolibri PE 与 autotools 不兼容）
- `privsep` 仍会进构建；**运行时弱化**在 P2-1

## 加密路径

| 路径 | 用途 |
|------|------|
| **冒烟** `--without-openssl` | 证明兼容层 + 交叉 autotools 可跑通；**无 RSA/DH-GEX**，不能对接标准 OpenSSH |
| **正线** LibreSSL | `scripts/build-openssh.ps1 -Mode --with-ssl`（需 `tmp/261216_libressl-kos-build/install` 或等价前缀） |

见 [`docs/deps-crypto-zlib.md`](deps-crypto-zlib.md)、[`ports/libressl-kos/README.md`](../ports/libressl-kos/README.md)。

## 部署与 VM 联调（待 `ssh` PE 就绪）

1. 将 `ssh`（及依赖 `libc.dll`、可选 `zlib.dll`）复制到 guest：
   - 共享夹 `kosbuild`：`tmp\261215 tcp-echo-build` 同级可新建 `tmp\261216_openssh-client-build\deploy\`
   - 或镜像内 `/sys/settings/ssh/bin/`
2. 配置目录（与 P1-1 一致）：`/sys/settings/ssh/`、`~/.ssh` 等效可写路径
3. **出站测试**（P3-2 用例 1）：
   - guest 内：`ssh -o StrictHostKeyChecking=no user@<宿主机LAN或NAT可达地址>`
   - 宿主机须运行标准 `sshd`；NAT 下 guest 出站通常可用，**无需**端口转发
4. **本回合未在 VM 内验收**「Kolibri → 外部 sshd」；交付物为可复现脚本 + 阻塞清单

### 已知编译阻塞（2026-12-16）

- 持续扩展 `ports/kos-posix/include/**`（如 `arpa/nameser.h`、`netinet/*`、`sys/termios.h`…）
- `openbsd-compat` / `ssh` 大量符号依赖：后续需把 `libkos_posix.a` 与 Kolibri `LDFLAGS` 写入生成 `Makefile` 或 `patches/`
- 正线须 **LibreSSL 全量 `libcrypto.a`** 后再开 `--with-ssl` 链接
- `gethostbyname` / DNS：当前 `kos_netdb` 仅 **IPv4 字面量**；真实主机名需后续解析器

完整错误摘录：`tmp/261216_openssh-client-build/logs/make-ssh-full.log`。

## 相关脚本

| 脚本 | 作用 |
|------|------|
| `scripts/build-openssh.ps1` | Windows 入口、CRLF 修复、调 WSL |
| `scripts/build-openssh.sh` | configure + make + 日志 |
| `scripts/kos32-openssh-cc.cmd` | autotools 下调用 `kos32-gcc`/`kos32-ld` |
| `scripts/build-kos-posix-lib.sh` | 生成 `libkos_posix.a` |