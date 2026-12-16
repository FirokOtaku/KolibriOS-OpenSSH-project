# LibreSSL → KolibriOS（`libressl-kos`）

正线交付须 **LibreSSL（或 OpenSSL API 兼容库）**，供 OpenSSH 9.9p2 链接 `libcrypto`。本目录只放 **补丁、Kolibri 专用头与构建脚本**，不直接改 `third_party/libressl` 上游树。

## 上游位置

- 源码：`third_party/libressl/`（`scripts/fetch-libressl.ps1` 拉取 **3.9.1** 官方 tar）
- OpenSSH 期望：LibreSSL **OpenSSL 1.1 风格 API**（非 OpenSSL 3 `EVP` 大改版专有路径）

## 当前进度（P1-2）

| 阶段 | 状态 | 说明 |
|------|------|------|
| 下载/解压 | ✅ | `fetch-libressl.ps1` + `README.kos.md` |
| 全量 `configure && make` | ⏳ 阻塞 | autotools 默认链接探测走 MinGW `crt2.o`；在 WSL 中跑 configure 即失败（见下） |
| 最小 `libcrypto` 对象 | ✅ 部分 | `kos32-gcc -c` 已编过 `crypto/chacha/chacha.c` → `chacha.o` |
| 静态库 `libcrypto.a` | ⏳ | 待补 `opensslconf.h` 生成、`hidden/` 命名空间与更多 `.c` 清单 |
| 对接 `kos_entropy_bytes` → `RAND_*` | P1-3 前 | 见 `ports/kos-posix` |

### configure 已知阻塞

1. **勿在 WSL 里当主机工具链跑 link 检测**：`kos32-gcc.exe` 产出 Kolibri PE，需 `-static -T app-dynamic.lds` + `-lc.dll`，与 autotools 默认 `conftest` 不兼容。
2. **下一步**：在 **Windows** 侧写 `config.site` / 缓存 `ac_cv_*`，或改 CMake 工具链；并为测试中链接传入与 `scripts/build-tcp-echo.ps1` 相同的 `LDFLAGS`。
3. 试跑日志：`tmp/261216_libressl-kos-build/work/configure.log`（WSL 探测用 `scripts/try-configure.sh`）。

## 快速验证（ChaCha 冒烟）

```powershell
$env:PATH = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin;$env:PATH"
powershell -ExecutionPolicy Bypass -File scripts\build-libressl-minimal.ps1
```

产物：`tmp/261216 libressl-kos-build/crypto_smoke`（guest 内需 `libc.dll`；不依赖 `libcrypto.dll`）。

### kos32 编译 LibreSSL `.c` 时注意

- `-I` 使用 **正斜杠**路径，并 **先** newlib：`third_party/kolibrios/contrib/sdk/sources/newlib/libc/include`
- `-include ports/libressl-kos/include/kos_libressl_shim.h`：禁用 `LCRYPTO_ALIAS` 等 OpenBSD 符号别名（kos32-gcc 无 `.global` 别名语法）
- 后续全量构建还需：`-I third_party/libressl/include`、生成的 `opensslconf.h`、`crypto/hidden` 等（见 `build-libressl-minimal.ps1`）

## 与 OpenSSH / P1-3 的衔接

- 交叉 `configure` 预期：`--with-ssl-dir=$PREFIX` 或 `CPPFLAGS/LDFLAGS` 指向本目录安装前缀
- `LIBS` 增加 `-lcrypto`（静态 `.a` 优先）；`zlib` 用 SDK `-lz.dll`（见 `docs/deps-crypto-zlib.md`）
- 并行冒烟（**非交付**）：`scripts/configure-openssh-smoke.ps1` / `.sh`

## P2-1 提醒

无 LibreSSL 时 OpenSSH `--without-openssl` **无 RSA host key**，与官方 asm `ssh`（RSA + DH-GEX）**不能互操作**；入站 `sshd` 对标准 OpenSSH 客户端需完整 `libcrypto`。