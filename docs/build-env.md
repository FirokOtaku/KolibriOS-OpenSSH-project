# 构建环境（本机）

## 工具链

| 组件 | 路径 |
|------|------|
| kos32 交叉工具（`msys-kos32-5.4.0`） | `C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\` |
| `kos32-gcc` | `C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\kos32-gcc.exe` |
| Kolibri SDK（`sdk-28-10-16`） | `C:\environments\kos32-sdk\`（解压后主要为 `lib\`） |

上游期望 MSYS 路径关系：`/home/autobuild/tools/win32/bin/kos32-gcc`（见 `third_party/kolibrios/build.txt`）。本机将 `win32\` 放在 `...\msys\home\autobuild\tools\win32\`，与约定一致。

### 下载（须代理）

安装包缓存在：`tmp\261215 安装kos32-toolchain\`

```powershell
curl.exe -L --proxy http://127.0.0.1:11080 -o msys-kos32-5.4.0.7z `
  http://ftp.kolibrios.org/users/Serge/new/Toolchain/msys-kos32-5.4.0.7z
curl.exe -L --proxy http://127.0.0.1:11080 -o sdk-28-10-16.7z `
  http://ftp.kolibrios.org/users/Serge/new/Toolchain/sdk-28-10-16.7z
```

失败时可设 `ALL_PROXY=socks5://127.0.0.1:11081` 重试。HTTP 代理：`http://127.0.0.1:11080`。

### 运行时依赖（Windows）

`msys-kos32` 包**不含**完整 MinGW/MSYS，仅含 `win32\` 树。`kos32-gcc.exe` 等为 **32 位**，启动时依赖 `libiconv-2.dll`（`dumpbin /dependents` 可见）。

当前将 **32 位** `libiconv-2.dll`（来自 Code::Blocks 17.12 捆绑 MinGW，`mingw32`）置于与编译器同目录：

`C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\libiconv-2.dll`

长期在 Windows 上编译时，仍建议按上游安装 MinGW 并进入 **MinGW/MSYS shell** 再调用 `kos32-gcc`；或自行将含 `libiconv-2.dll` 的 32 位 MinGW `bin` 加入 `PATH`。

### 验证（2026-12-15）

```text
PS> & C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\kos32-gcc.exe --version
kos32-gcc.exe (GCC) 5.4.0
Copyright (C) 2015 Free Software Foundation, Inc.
...

PS> & ...\kos32-ld.exe --version
GNU ld (GNU Binutils) 2.26.20160125
...

PS> & ...\kos32-ar.exe --version
GNU ar (GNU Binutils) 2.26.20160125
```

`bin` 内关键工具：`kos32-gcc.exe`、`kos32-ld.exe`、`kos32-ar.exe`。

### 额外 32 位运行时 DLL（cc1）

仅有 `libiconv-2.dll` 时 `kos32-gcc --version` 可用，但 **`cc1.exe` 仍会缺 DLL**（退出码 `0xC0000135`）。已补到同目录：

| DLL | 来源 |
|-----|------|
| `libiconv-2.dll` | Code::Blocks 17.12 MinGW（x86） |
| `libgmp-10.dll` | MinGW Base `libgmp-*-mingw32-dll` |
| `libmpfr-4.dll` | MinGW Base `libmpfr-*-mingw32-dll` |
| `libmpc-3.dll` | MinGW Base `libmpc-*-mingw32-dll` |

缓存：`tmp\261215 安装kos32-toolchain\`。

## 编译 TCP echo / Hello / kos-posix 自测

```powershell
$env:PATH = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin;$env:PATH"
powershell -ExecutionPolicy Bypass -File scripts\build-tcp-echo.ps1
```

产物：`tmp\261215 tcp-echo-build\hello`、`tcp_echo`、`kos_posix_test`（及 `.bin`）。`kos_posix_test` 在 guest 调试台输出熵/passwd/socket 非阻塞自检结果。链接方式对齐官方：`app-dynamic.lds` + `-lc.dll -ldll -lgcc`（`libc.dll.a` 来自 `C:\environments\kos32-sdk\lib`，`libgcc.a` 来自仓库内 `third_party/kolibrios/contrib/sdk/lib`）。

运行时依赖：KolibriOS 上需有 **`libc.dll`**（发行镜像通常在 `/sys/lib`）。

## VirtualBox 端口与共享目录

VM 名：`KolibriOS`（`I:\vms\KolibriOS`）

| 规则 | 宿主机 | 客户机 |
|------|--------|--------|
| `tcp-echo` | TCP 2222 | 2222 |
| `ssh`（预留） | TCP 22222 | 22 |

共享文件夹：`kosbuild` → `tmp\261215 tcp-echo-build`（若客户机启用 VBoxGuest，路径形如 `/vbox/1/kosbuild`）。

验证 echo（客户机已跑 `tcp_echo` 后）：

```powershell
# 示例：向 NAT 转发端口发数据
Test-NetConnection 127.0.0.1 -Port 2222
```

## P1-2 依赖冒烟（zlib / LibreSSL 方向）

详见 [`docs/deps-crypto-zlib.md`](deps-crypto-zlib.md)。

```powershell
$env:PATH = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin;$env:PATH"
# 未解压 LibreSSL 时会自动调用 fetch（需代理 11080）
powershell -ExecutionPolicy Bypass -File scripts\fetch-libressl.ps1
powershell -ExecutionPolicy Bypass -File scripts\build-deps-smoke.ps1
powershell -ExecutionPolicy Bypass -File scripts\build-libressl-minimal.ps1
```

| 产物 | 说明 |
|------|------|
| `tmp\261216 deps-smoke-build\zlib_smoke` | 链接 `C:\environments\kos32-sdk\lib\libz.dll.a` |
| `tmp\261216 libressl-kos-build\crypto_smoke` | 链入自编译 `chacha.o`（非完整 libcrypto） |

OpenSSH `--without-openssl` 配置草稿：`scripts/configure-openssh-smoke.ps1` / `.sh`（**非交付**）。

## P1-3 OpenSSH 客户端交叉构建

详见 [`docs/openssh-client-mvp.md`](openssh-client-mvp.md)。

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-openssh.ps1
```

## Debian Linux 云电脑（2026-12-16）

本机为 Debian 13（x86_64）。工具链与缓存放在工作区磁盘，避免系统盘重置丢失：

| 组件 | 路径 |
|------|------|
| Linux kos32 交叉工具（`x86_64-linux-kos32-5.4.0`，ELF64） | `/workspace/environments/kos32-gcc/win32/` |
| `kos32-gcc` | `/workspace/environments/kos32-gcc/win32/bin/kos32-gcc` |
| Kolibri SDK（`sdk-28-10-16`） | `/workspace/environments/kos32-sdk/lib` |
| cc1 运行时旧库（`libisl.so.10`、`libmpfr.so.4`） | `/workspace/environments/kos32-runtime/lib` |
| 下载缓存 | `/workspace/environments/downloads/` |

加载环境：

```bash
source scripts/kos-env.sh
kos32-gcc --version   # (GCC) 5.4.0
```

P1-3 冒烟（`--without-openssl`）Linux 入口：

```bash
bash scripts/build-openssh-linux.sh
```

LibreSSL 源码（gitignore，不提交）：

```bash
bash scripts/fetch-libressl.sh
```

### 系统盘 apt 包（重置后需重装）

```bash
sudo apt-get install -y make autoconf automake libtool libc6-i386 lib32gcc-s1 lib32stdc++6
```

说明：Linux 版 `kos32-gcc` 本身是 64 位 ELF，不依赖 `libc6-i386`；`libisl.so.10` / `libmpfr.so.4` 已解压到工作区 `kos32-runtime`，通过 `kos-env.sh` 设置 `LD_LIBRARY_PATH`。`7zip`/`curl` 本机通常已有。

工具链下载（HTTPS）：

```bash
curl -L -o /workspace/environments/downloads/x86_64-linux-kos32-5.4.0.7z \
  https://ftp.kolibrios.org/users/Serge/new/Toolchain/x86_64-linux-kos32-5.4.0.7z
curl -L -o /workspace/environments/downloads/sdk-28-10-16.7z \
  https://ftp.kolibrios.org/users/Serge/new/Toolchain/sdk-28-10-16.7z
```
