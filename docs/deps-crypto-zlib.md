# 压缩与加密依赖（P1-2）

OpenSSH 9.9p2 正线：**zlib 压缩** + **LibreSSL/OpenSSL `libcrypto`**。`--without-openssl` 仅作 OS 适配冒烟，**不能**作为与标准 OpenSSH / Kolibri asm `ssh` 互操作的交付形态。

## zlib

### 来源

| 用途 | 路径 |
|------|------|
| 头文件 | `third_party/kolibrios/contrib/sdk/sources/zlib/zlib.h` |
| 源码（自编译 DLL 时） | `third_party/kolibrios/contrib/sdk/sources/zlib/` |
| **链接（推荐）** | `C:\environments\kos32-sdk\lib\libz.dll.a`（导入库）+ 运行时镜像内 `zlib.dll` |
| 静态备选 | 同目录 `libz.a`（与官方 SDK 构建一致时可链入 PE） |

官方构建参考：`contrib/sdk/sources/zlib/Tupfile.lua`（`kos32-ld` + `dll.lds` → `libz.dll` / `libz.dll.a`）。

### 链接方式（与 `libc.dll` 应用相同模式）

与 `scripts/build-tcp-echo.ps1` 相同链接骨架，额外：

```text
-L C:\environments\kos32-sdk\lib
-lz.dll
```

完整标志示例：

```text
kos32-ld -static -S -T .../app-dynamic.lds --image-base 0 -L <sdk>/lib -L .../contrib/sdk/lib \
  -o app.exe app.o ... -lgcc -lz.dll -lc.dll -ldll
```

若改链静态 `libz.a`，可去掉对 guest `zlib.dll` 的依赖，但 PE 体积增大；OpenSSH 首版可与镜像自带 `zlib.dll` 对齐。

### 验证

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-deps-smoke.ps1
```

生成 `tmp/261216 deps-smoke-build/zlib_smoke`（`compress` / `uncompress` 自检）。

## LibreSSL / OpenSSL API

| 项 | 约定 |
|----|------|
| 选定上游 | **LibreSSL 3.9.1**（`third_party/libressl`，`scripts/fetch-libressl.ps1`） |
| 移植壳 | `ports/libressl-kos/` |
| 目标 | 静态 `libcrypto.a`（及后续按需 `libssl.a`）安装到 `tmp/.../install` 或 `ports/libressl-kos/stage/` |

进度与阻塞点：`ports/libressl-kos/README.md`。

### 熵（P1-1 → P1-3）

`kos_entropy_bytes`（`ports/kos-posix`）将在链接 `libcrypto` 后接到 `RAND_seed` / 自定义 `RAND_method`；当前仍用混采桩，**不**替代长期 `libcrypto` PRNG。

## OpenSSH `--without-openssl` 冒烟（非交付）

| 能力 | 有 OpenSSL/LibreSSL | `--without-openssl` |
|------|---------------------|---------------------|
| RSA host key / ssh-rsa | ✅ | ❌ |
| DH-GEX | ✅ | ❌（曲线类 KEX 为主） |
| 与 Kolibri asm `ssh` 互操作 | 可配置对齐 | ❌ |
| 与标准 `ssh`/`sshd` | 目标态 | 仅验证能编过 |

脚本与开关清单：`scripts/configure-openssh-smoke.ps1`、`.sh`。