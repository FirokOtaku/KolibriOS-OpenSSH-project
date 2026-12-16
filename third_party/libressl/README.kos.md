# LibreSSL（KolibriOS 交叉编译用）

本目录**不随 git 提交完整上游树**（见仓库根 `.gitignore`）。版本钉死：

| 项 | 值 |
|----|-----|
| 发行版 | **LibreSSL 3.9.1** |
| 来源 | https://ftp.openbsd.org/pub/OpenBSD/LibreSSL/libressl-3.9.1.tar.gz |
| SHA256 | `6da0b954695f7ee62b03f64200a8a4f02af93717b60cce04ab6c8df262c07a51`（本机 tar，可用 `certutil -hashfile` 复核） |

## 复现解压

```powershell
powershell -ExecutionPolicy Bypass -File scripts\fetch-libressl.ps1
```

解压后本目录应出现 `configure`、`crypto/`、`include/openssl/` 等，与官方 tar 顶层一致。

## 构建入口

见 `ports/libressl-kos/README.md` 与 `scripts/build-libressl-minimal.ps1`。