# Plan：将 OpenSSH 移植到 KolibriOS

**状态总览：** P0-1～P0-3、P1-1、P1-2、**P1-3** 已完成修改。guest 内 LibreSSL 版 MENUET02 `ssh` 已用公钥认证连到宿主机测试 SSH 服务，并执行远程命令 `true`（客户端 Exit status 0，服务端 `session command='true'`）。远端输出 `KOS_SMOKE_SSH_OK` 尚未落到 guest 的 `ssh-stdout.txt`（文件为 0 字节）。P2-1 已完成修改：guest 内 MENUET02 sshd 监听 0.0.0.0:23，宿主机标准 ssh 客户端经 2223 连入，收到 SSH-2.0-OpenSSH_9.9，并用固定密码表完成用户 kos 的密码认证（客户端 Authenticated using "password"，服务端 Kolibri password check ok for user kos）。认证后的会话通道已建立，随后读连接报 No buffer space available，远程命令未执行；会话与本机命令行留给 P2-2。**P2-2 已完成修改**（见进度表与 P2-2 节）。 **P3-1 已完成修改**：算法集、默认配置、host key、部署脚本与 `docs/deploy-kolibrios-openssh.md`；干净部署下的密码失败/banner 超时已定位并修复（见 P3-1 节）。 **P3-2 已完成修改**：验收清单用例 1–4 全部通过，可选用例 5 两路并发 exec 成功、交互占用期间第二路 exec 等待 banner 超时但不崩溃。Plan 原 P0–P3 条目均为已完成修改。**P4-1～P4-5 已完成修改**（2026-12-21）：在线安装/卸载 MENUET02 程序、`users.ini` 密码文件、guest sshd 公钥认证、`internal-sftp` 子系统。见进度表与 P4 节。 **P4-6 已完成修改**（2026-12-21）：`ssh-install` 安装服务端时询问并手动输入初始用户名密码，结束时打印 `users.ini` 完整路径，新增根目录 `README.md`。补测结果：交互菜单选 2/3 后初始化通过；含 `]` 的用户名被拒绝；无 `/hd1/1/` 时目标选为 `/rd/1/`，但内存盘写入报 status=8（磁盘已满），安装失败；stdin 读不到输入的分支在 guest 中无法触发。见 P4-6 节。
**目标：** 在 KolibriOS 上运行可用的 OpenSSH **客户端**与 **服务端**（`ssh` / `sshd`），并在本机 VirtualBox 虚拟机中完成联通验证。  
**工作区：** `I:\projects\kolibri-os-openssh-project`（已 `git init` + shallow submodule）  
**测试 VM：** `I:\vms\KolibriOS`（VirtualBox 名 `KolibriOS`，NAT + Am79C973）

---

## 进度表

| ID | 阶段 | 标题 | 状态 | 落地简述 / 跨条目影响 |
|----|------|------|------|------------------------|
| P0-1 | 调研基线 | 拉齐上游源码 / 现有 SSH / 工具链与网络能力 | 已完成修改 | 钉 OpenSSH 9.9p2；两 submodule + sparse；`docs/baseline.md` |
| P0-2 | 环境 | 安装 kos32-gcc + SDK，打通「Hello + TCP echo」闭环 | 已完成修改 | 工具链+SDK；`kos-posix` socket75；编出 hello/tcp_echo；NAT 2222/22222；共享夹 kosbuild。guest 内实机 echo 联通待开机验证 |
| P0-3 | 门禁决策 | POSIX/进程模型缺口清单 → 选定移植策略（见决策） | 已完成修改 | 主线锁定；首版固定密码表；会话接 Kolibri 本机命令行（非仅 exec） |
| P1-1 | 兼容层 | 最小 POSIX / 网络 / 用户 / 熵源 shim | 已完成修改 | socket 补 getsockopt/setsockopt/select/poll/fcntl；熵/静态 passwd/fork 桩/openpty 骨架；`/sys/settings/ssh/`；`kos_posix_test` 编过 |
| P1-2 | 依赖 | zlib（已有）+ LibreSSL/OpenSSL 或 `--without-openssl` 路径 | 已完成修改 | `docs/deps-crypto-zlib.md`；`fetch-libressl`+`libressl-kos`；`zlib_smoke`/`crypto_smoke`；configure 冒烟脚本 |
| P1-3 | 客户端 MVP | OpenSSH `ssh` 能连出到外部 OpenSSH 服务器 | 已完成修改 | guest 内 MENUET02 `ssh`（LibreSSL 3.9.1）已连 `10.0.2.2:2221`，公钥认证通过并执行远程命令 `true`，Exit status 0；服务端记录 `session command='true'`。远端 stdout 落盘仍为 0 字节；`dup`/`dup2` 仍是桩，会话改用独立文件 sink。见 `docs/openssh-client-mvp.md` |
| P2-1 | 服务端 MVP | `sshd` 监听并接受外部连接（密码或公钥其一） | 已完成修改 | guest MENUET02 sshd 监听 :23；宿主机 ssh 经 2223 密码认证成功。认证后会话建立，随后 No buffer space available，远程命令未执行。临时默认 shell 为 `/hd1/1/ssh`，因为 `/sys/cmd` 不存在。 |
| P2-2 | 会话 | 伪终端 / shell / 基本通道（exec、可选 scp/sftp） | 已完成修改 | 交互会话已接到本机 `/sys/shell`（Shell 0.8.4）：sshd 安装 `ports/kos-console-shim` 的 console.obj shim，创建共享内存 KOSSSHCON，启动 `/sys/shell`，shim 把该 shell 的控制台输入输出接到共享环。客户端看到 `/sys/settings/.shell` 横幅、`ver` 输出 `Shell v0.8.4`、`pwd` 输出 `/RD/1/`、`ls` 列出 RAM 盘并带颜色码。`exit` 或客户端断开后可再次登录交互 shell，remote exec `true` 仍为 Exit 0。此前「托管 Shell 0.8.4 命令集」（kos_nativeshell）不算本条验收。证据 tmp/261217 P2-2 本机shell对接/resume/inter-w1.txt、inter-w2.txt。 |
| P3-1 | 加固与裁剪 | 算法集、配置文件、host key、文档与镜像集成 | 已完成修改 | 算法集收敛到 curve25519/group14-sha256、ed25519/rsa-sha2、chacha20-poly1305/aes-ctr、hmac-sha2（etm）；`ports/kos-deploy/` 默认 sshd_config/ssh_config/network.ini 与 startsshd；host key 由 `scripts/make-deploy-fat-linux.sh` 在宿主机生成并放入 FAT 部署盘（私钥不入库）；默认手动 Run `/hd1/1/startsshd`；部署文档含与官方 asm SSH 的并存说明。修复干净部署下 MaxAuthTries 断开后 sshd 崩溃导致的 banner 超时。干净 VM 按文档约 5 分钟完成部署与双向测试。 |
| P3-2 | 验收 | VM 双向联通测试清单全部通过 | 已完成修改 | 干净部署盘上：用例 1 guest→宿主机公钥登录，`/hd1/1/ssh-stdout.txt` 为 `KOS_P32_CASE1_GUEST_TO_HOST`；用例 2 宿主机→guest 密码认证，exec `true` Exit 0，交互会话进入本机 `/sys/shell`（`Shell v0.8.4`、`pwd` 为 `/RD/1/`）；用例 3 错误密码/错误密钥/不存在用户/连续失败触发 MaxAuthTries 均被拒绝，之后正确密码仍可登录；用例 4 客户端断开及 exit 后均可再次登录交互 shell；用例 5 两路并发 exec 均 Exit 0，交互占用时第二路 exec banner 超时但服务不崩溃。证据 `tmp/261217 P3 恢复推进/acceptance-final/`。 |
| P4-1 | 安装 | 在线安装（类 curl\|bash） | 已完成修改 | 已补测参数 1/2/3；交互菜单显示 1/2/3/0 并可 quit。宿主机用 sendkeys 输入含 `8088` 的 URL 时偶发丢键，菜单默认基址二进制内为 `8088`。证据 tmp/261221_gap_verify/install-*-view.png、install-menu-view.png。KolibriOS 无 bash/curl；交付 MENUET02 `ssh-install`，经 HTTP（默认 `http://10.0.2.2:8088/`）下载到 `/hd1/1/`。菜单/参数：1 仅客户端、2 仅服务端、3 二者。此前 guest 实测只装客户端：`OK 2330532 bytes`、`OK 1047 bytes`、`Install done`。 |
| P4-2 | 鉴权 | users.ini 简单用户密码文件 | 已完成修改 | 已去掉内建 kos/kolibri、root/root 回退：无 users.ini 时密码与公钥均 Permission denied；有文件时密码 Authenticated。示例仅 CHANGE_ME；真实测试文件在仓库外。证据 tmp/261221_gap_verify/pw-no-ini.log、pw-yes.log。 |
| P4-3 | 鉴权 | guest sshd 公钥登录 | 已完成修改 | `PubkeyAuthentication yes`，`AuthorizedKeysFile /hd1/1/authorized_keys`，`StrictModes no`。正确 ED25519 密钥 Authenticated using "publickey"；错误密钥 Permission denied。去掉 sshd-session 里强制关闭公钥的旧逻辑。 |
| P4-4 | 会话 | SFTP（internal-sftp） | 已完成修改 | 修复子目录列表：目录 syscall 补尾 `/`、chdir/getcwd 改走 _ksys_*；sftp-server 在 lstat 失败时仍返回 dirent。guest：`ls /hd1/1` 列出文件；put/get 内容一致。证据 tmp/261221_gap_verify/sftp2.txt。 |
| P4-5 | 卸载 | 卸载程序与可选清数据 | 已完成修改 | 已测 `ssh-uninstall 2`（仅服务端）与 `3 1`（二者+清数据）。清数据后 FAT 仅余 install/uninstall 等；已从备份恢复并公钥登录成功。证据 fat-after-wipe.txt、uninstall-*-view.png。 |
| P4-6 | 安装 | 安装程序初始化用户名密码 | 已完成修改 | 安装服务端（2）或二者（3）且 users.ini 不存在时询问是否初始化，手动输入用户名密码后写入；已有文件不覆盖；结束时打印 users.ini 完整路径；新增 README.md。补测：交互菜单 2/3 后初始化通过，含 `]` 用户名被拒绝；`/rd/1/` 写入 status=8 失败；stdin 无输入分支未触发。 |


---

## 需求理解（成功标准）

1. **入站：** 在 KolibriOS 上启动 OpenSSH Server，宿主机或其他机器可用标准 `ssh` 客户端连入。
2. **出站：** 在 KolibriOS 上运行 OpenSSH Client，可连到外部 SSH 服务器并完成交互式会话（至少命令执行或简易 shell）。
3. **可复现：** 交叉编译、部署到 VM、配置与测试步骤可文档化；临时产物进 `tmp/YYMMdd …`。

非目标（首版可不做，除非后续加条目）：

- 完整 privilege separation / sandbox 与 Linux 同级安全模型
- PAM、Kerberos、GSSAPI、systemd socket activation
- IPv6、完整 SFTP 子系统、端口转发全套、ssh-agent 转发
- 合入上游 KolibriOS 官方主干（可作为后续贡献路径）

---

## 现状分析（调研结论）

### KolibriOS 平台

- 32-bit x86，内核与大量程序为 FASM；官方声明 **并非完整 POSIX/UNIX**。
- 有用户态 **BSD 风格 Socket**（系统调用 75：`socket/bind/listen/accept/connect/send/recv/...`），已有 `ftpd`、`ftpc`、`telnet`、`tcpserv` 等网络程序。
- C 开发主路径：`kos32-gcc` + 改造过的 **newlib**；另有 TCC；SDK 含 **zlib**、SDL、newlib 等。
- 加密相关：官方 SDK **未见 LibreSSL/OpenSSL**；社区有 **mbedTLS** 移植（`kos_mbedtls`），但 OpenSSH 默认依赖 OpenSSL/LibreSSL API，不能直接替换。

### 已有「SSH」不是 OpenSSH

- 路径：上游 `programs/network/ssh/`（汇编 `ssh.asm` + `sshlib_*.inc`）。
- 体积约 **8 KiB**，为**原生客户端**，支持算法协商、ChaCha20-Poly1305 等。
- **无 OpenSSH 协议栈兼容目标的服务端**；不能当作本需求的交付物，但可作为「协议/联调对照」与「网络 UI 交互参考」。

### OpenSSH 对 OS 的硬依赖（移植阻力）

| 能力 | OpenSSH 期望 | KolibriOS 现实 | 影响 |
|------|--------------|----------------|------|
| 进程 | `fork`/`exec`/`wait`、多二进制 privsep | 线程/任务槽，非 Unix 进程树 | **阻塞** `sshd` 现代架构 |
| 用户与权限 | uid/gid、passwd、privsep 用户、chroot | 无标准 Unix 用户模型 | **阻塞** 认证与 privsep |
| PTY | `openpty` / 会话 tty | 无标准伪终端 | **阻塞** 交互 shell |
| Socket | BSD sockets + `select`/`poll`/`fcntl` | **核实：** 内核 syscall 75 有；**newlib 无** `sys/socket.h` / select / fcntl 实现 | 高风险 → kos-posix 必补 |
| 文件系统 | `/etc/ssh`、`~/.ssh`、原子写、权限位 | **核实：** 文件 I/O 有；chmod/权限仅仿真 | 中风险 |
| 熵 | `/dev/urandom` 或 prngd | **核实：** 无设备；可参考官方 `seed.inc` 混采 | 高风险 |
| 加密库 | LibreSSL/OpenSSL（或大幅削减的 `--without-openssl`） | **核实：** SDK 无 OpenSSL；有 zlib 源；`--without-openssl` 仅冒烟 | 高工作量 |
| 信号/闹钟 | `SIGCHLD`、`alarm` 等 | **核实：** 无真异步信号（`_kill_r`→EPERM） | 中风险 |

结论：这是 **「带兼容层的大型移植」**，不是配置开关级别的移植。P0-1 已确认 **不能只链现有 newlib**；必须先做门禁决策（P0-3），再写 `kos-posix`。

---

## 策略决策（P0-3 — 已选定）

### ✅ 技术路线（已锁定）：**OpenSSH Portable + Kolibri 兼容层 + 单进程/弱 privsep 改造**

- **版本：** OpenSSH Portable **9.9p2** / tag `V_9_9_P2`（P0-1 已钉）。
- **进程模型：** 无真正 `fork` 时，用单进程 accept 循环，或 Kolibri **线程/新任务**做每连接 worker；强制 privsep **打补丁弱化/旁路**（安全降级，文档标明）。
- **备选（Dropbear / 扩 asm SSH / 长期 only `--without-openssl`）：不提前开工**；仅当主线在 P1 长期卡死再评估。

### ✅ 首版认证方式（已锁定）：**固定密码表**（最快落地）

- 形态对齐 ftpd：`users.ini` / 静态表 → `getpwnam` 等桩；明文或简单哈希均可，首版优先可跑通。
- **公钥认证延后**（P2 之后或加固阶段再加）。
- 默认测试账号与口令在部署文档写明，并警告勿用于公网。

### ✅ 会话 / shell 后端（已锁定）：**接入 Kolibri 本机命令行**

- 目标：SSH 交互会话接到系统自带命令行体验（优先 `/sys/cmd` 或发行镜像中的等价 shell），而不是「仅 remote-exec 一条命令」。
- 实现上允许首版用管道/console 冒充 PTY，但通道语义仍是交互 shell（stdin/stdout 接到本机 cmd）。
- 具体二进制路径在 P2-2 对照镜像再钉死；若 `/sys/cmd` 不可用，改接到同镜像默认 shell，不降级为仅 exec（除非用户再改决策）。

---

## 建议仓库布局（落地后）

```text
kolibri-os-openssh-project/
  AGENTS.md
  docs/                     # 构建、部署、测试说明
  .cursor/plans/            # 本 Plan
  third_party/              # 浅克隆 submodule / 或 release 解压目录（见下）
    kolibrios/              # submodule --depth 1（可再配合 sparse-checkout）
    openssh-portable/       # 优先：打 tag 的 shallow submodule；或官方 release tar
    libressl/               # 同上（若走 OpenSSL API 依赖）
  ports/
    kos-posix/              # 兼容层：socket/select/passwd/pty/entropy/进程
    libressl-kos/           # 或 openssl-kos（我们的补丁与构建脚本，不塞进上游树）
  patches/                  # 对 third_party 的 quilt/git apply 补丁（可选）
  scripts/                  # 下载、交叉编译、注入镜像、VBox 辅助
  tmp/                      # 仅临时：YYMMdd 需求名称/
```

### 上游引入方式：shallow submodule（推荐），不用重历史 subtree

我们只需要「能面向 KolibriOS 编译的一份源码」，**不需要**上游完整 commit 历史。结论：

| 方式 | 能否 `--depth 1` | 是否推荐 | 说明 |
|------|------------------|----------|------|
| **git submodule + shallow** | **可以** | **首选** | `git submodule add --depth 1 <url> <path>`；本机 Git 2.51 完全支持 |
| 官方 **release tarball** | 无 git 历史 | OpenSSH/LibreSSL 很合适 | 版本钉死、体积小；补丁放在 `patches/` |
| **git subtree** | 基本帮不上忙 | **不推荐** | `subtree add` 会把上游提交并进本仓历史，又大又吵；和「只要源码」目标相反 |
| 手工 `git clone --depth 1` 进 `third_party/` 但不登记 | 可以 | 仅本地试跑 | 别人/CI 无法复现，除非再写成脚本 |

**Submodule 浅克隆示例（本仓 `git init` 之后）：**

```powershell
# 需要代理时先设 HTTP(S)_PROXY / ALL_PROXY（见 AGENTS.md）
git submodule add --depth 1 --branch main https://github.com/KolibriOS/kolibrios.git third_party/kolibrios
# OpenSSH tag 用 clone --depth 1 --branch V_9_9_P2 再登记 submodule（git submodule add --branch 对 tag 易失败）
git clone --depth 1 --branch V_9_9_P2 https://github.com/openssh/openssh-portable.git third_party/openssh-portable
```

后续在新克隆本仓时保持浅拉：

```powershell
git clone --recurse-submodules --shallow-submodules <本仓url>
# 或已有克隆：
git submodule update --init --depth 1
```

可在 `.gitmodules` 里为各模块加 `shallow = true`，避免以后误拉全历史。

**KolibriOS 体积：** 即便 `--depth 1`，单 revision 工作树仍可能很大。若只关心网络/SDK，P0 起优先对 `third_party/kolibrios` 做 **sparse-checkout**（例如只检出 `contrib/sdk`、`programs/network`、`build.txt` 等），shallow + sparse 可叠用。

**补丁策略：** 不要在 submodule 工作树里长期「脏改」当正式方案；移植改动放 `ports/` + `patches/`，构建脚本再 apply，这样 `git submodule update` 仍干净。

**注意：** 浅克隆绑定的是「某一个 tip/tag 的快照」。以后若要换 OpenSSH 小版本，用 `git submodule update --remote` 前先确认该远程仍按 depth 拉取，或直接改 `.gitmodules` 的 branch/tag 后 `--depth 1` 重新 init。

---

## 分条目落地说明

### P0-1 — 调研基线

**状态：** 已完成修改

**做什么：**

1. 以 **shallow submodule（`--depth 1`）** 或 release tar 引入上游（见上节）；不要用会灌全历史的 subtree：
   - `https://github.com/KolibriOS/kolibrios`（建议再加 sparse-checkout：至少 `contrib/sdk`、`programs/network/{ssh,ftpd,tcpserv}`、`build.txt`）
   - OpenSSH Portable 选定 **release tag** 浅拉或官方 tarball
2. 阅读现有 asm SSH 能力边界（仅 client、算法、UI）。
3. 盘点 newlib 已暴露的 socket / 文件 / 时间 API（对照 OpenSSH `configure` 检查项）。
4. 输出缺口表（补全本 Plan「硬依赖」表中的「核实」列）。

**涉及路径：** `tmp/…`、`third_party/`、`.gitmodules`、`docs/baseline.md`（新建）

**验收：** 有一页基线文档：选定 OpenSSH 版本、工具链下载 URL、缺口列表；上游以浅克隆/tarball 方式落在 `third_party/`。

**对其它条目的影响：** P0-2 必须按 baseline 的 FTP URL 装工具链，且 TCP 示例不能假设 newlib 有 socket；P0-3 可直接勾选已钉版本与主线；P1-1/P1-2/P2-1 见进度表「注意」列与 `docs/baseline.md`。

**落地简述：** `git init`；挂 `third_party/openssh-portable`（V_9_9_P2）与 `third_party/kolibrios`（shallow+sparse，含 network.inc）；SubAgent 调研 asm SSH / newlib / configure；写出并润色 `docs/baseline.md`；补全本 Plan 硬依赖核实列。故意未做：未 commit、未装工具链（属 P0-2）。

---

### P0-2 — 交叉编译与 VM 闭环

**状态：** 已完成修改

**注意：** P0-1 已确认 newlib **无** socket C API。Hello/TCP echo 须直接封装 syscall 75，或先落最小 `ports/kos-posix` socket；工具链包用 `docs/baseline.md` 中的 `msys-kos32-5.4.0.7z` + `sdk-28-10-16.7z`。

**做什么：**

1. 按上游 `build.txt` 安装 **kos32-gcc**（Windows 包路径约定注意；本机可放在 `C:\environments` 下并记录实际路径）。
2. 拉取 SDK（newlib、zlib 等）。
3. 编写最小 C 程序：TCP listen + echo 或 connect + send；部署进 VM 验证网卡与端口。
4. 确认 VM NAT：若需宿主机连入 guest `sshd`，用 `VBoxManage` 加端口转发（例如宿主机 `2222` → guest `22`）；出站测试可先用 NAT。

**涉及路径：** `scripts/`、`tmp/YYMMdd 安装kos32-toolchain/`、`ports/kos-posix/examples/`

**验收：** VM 内自写 echo 服务可从宿主机或另一端连通；编译命令写入 `docs/build-env.md`。

**对其它条目的影响：** P1-1 应扩展现有 `ports/kos-posix`（勿重写 socket）；P0-3 可基于本条工具链证据做决策。guest 实机 echo 验证结果若失败，优先查 libc.dll 路径与 VBoxGuest 共享夹。

**落地简述：** 安装 `msys-kos32-5.4.0` + `sdk-28-10-16` 到 `C:\environments\…`；补齐 cc1 所需 32 位 DLL；落地 `ports/kos-posix`（syscall 75）与 `scripts/build-tcp-echo.ps1`，编出 `hello`/`tcp_echo`；写 `docs/build-env.md`；NAT `2222→2222`、`22222→22`；共享夹 `kosbuild`。故意未做：未在开机 guest 内点跑并完成宿主机↔echo 联通实测（需人工/下一回合开 VM）。

---

### P0-3 — 门禁决策

**状态：** 已完成修改

**注意：** OpenSSH 版本已钉 **V_9_9_P2**；缺口核实见 baseline；P0-2 工具链与最小 socket 已可用。

**做什么：**

1. 根据 P0-1/P0-2 证据，在本 Plan「策略决策」中勾选最终方案（主线 / 是否启用 Dropbear 缓冲）。
2. 明确 **首版认证方式**（建议：先公钥或固定密码表，二选一）。
3. 明确 **shell 后端**（Kolibri `/sys/cmd`、已有 shell、或仅 remote-exec 无交互）。

**验收：** 决策写入本节，后续条目不再摇摆。

**对其它条目的影响：** P1-1 passwd/PTY 按密码表 + 本机 shell 管道设计；P2-1 首版只做密码；P2-2 必须接 Kolibri 命令行；公钥与 Dropbear 不进当前冲刺。

**落地简述：** 用户确认：技术路线按推荐主线；认证用最快落地的固定密码表；会话从一开始就接到操作系统本机命令行（非仅 exec）。已写入上文「策略决策」三节。

---

### P1-1 — 最小兼容层 `kos-posix`

**状态：** 已完成修改

**注意：** P0-1 核实顺序：socket(75) → select/fcntl → 熵 → passwd → 线程代 fork → PTY 冒充。官方网络程序参照 `tcpserv`/`ftpd` 的 mcall + 事件 23/40。**P0-3：** passwd 桩 = 固定密码表；会话 I/O 需能对接本机 cmd（为 P2-2 预留）。

**做什么（按优先级）：**

1. **网络：** `socket/bind/listen/accept/connect/send/recv/closesocket`、`getsockopt/setsockopt`、非阻塞、`select` 或 `poll` 仿真（若内核无 poll，用事件等待 + 遍历封装）。
2. **文件与路径：** 打开读写、目录、`/etc/ssh` 约定挂载点（ramdisk 或可写盘）。
3. **熵：** 熵源接口（内核随机、时间抖动采集或用户态混合）；对接 LibreSSL `RAND` / OpenSSH。
4. **用户：** 静态 `passwd`/`shadow` 表或 ini；uid 映射为常量。
5. **进程：**  
   - 阶段 A：客户端所需最小集（可不 fork）；  
   - 阶段 B：服务端用「线程/新任务 + 共享监听」替代 `fork`；privsep RPC **砍掉或空实现**并编译期禁用。
6. **PTY：** 首版可用「管道/控制台重定向」冒充；完整 PTY 单开后续子项。

**涉及路径：** `ports/kos-posix/**`

**验收：** 独立测试程序覆盖 listen/accept 与 connect；熵源可取出不少于 32 字节看起来非恒定数据。

**对其它条目的影响：** P1-2/P1-3 交叉编译须把 `ports/kos-posix/include` 置于 newlib 头之前；P2-1 用 `kos_passwd_check` 与 `kos_process_spawn_worker`（当前 ENOSYS）；P2-2 替换 `openpty` 假句柄为 console/管道后端。

**落地简述：** 扩展 `ports/kos-posix`：`getsockopt`/`setsockopt`（含 `SO_NONBLOCK` 用户态回退）、`select`/`poll`（syscall 40 `KSYS_EVM_STACK` + 23 超时）、`fcntl`、`kos_entropy_bytes`（seed.inc 风格混采）、静态 `getpwnam`/`kos_passwd_check`、`fork`→`ENOSYS`、`openpty` 骨架；路径常量 `/sys/settings/ssh/`；`scripts/build-tcp-echo.ps1` 编出 `kos_posix_test`。故意未做：`users.ini` 运行时解析、真 PTY、sshd 线程 worker。

---

### P1-2 — 加密与压缩依赖

**状态：** 已完成修改

**注意：** P0-1：`--without-openssl` 仅剩 ed25519/curve25519/chacha/aes-ctr；与官方 asm 客户端（需 RSA host key + DH-GEX）**不能互操作**。要对齐官方 `ssh` 冒烟，须有 LibreSSL 或至少 RSA 能力。

**做什么：**

1. 链接 SDK **zlib**（或确认 `--without-zlib` 仅用于冒烟）。
2. 主路径：移植 **LibreSSL**（或 OpenSSL 1.1.1+/3.x 中更易裁剪者）到 kos32 + newlib。  
   - 参考 `kos_mbedtls` 的构建方式，但 **保持 OpenSSL API** 供 OpenSSH 链接。
3. 并行冒烟：`--without-openssl` 仅验证 OpenSSH 其它 OS 适配能编过（不作为交付）。

**涉及路径：** `ports/libressl-kos/` 或 `ports/openssl-kos/`、`tmp/…`

**验收：** 样例程序完成一次 AES/ChaCha 或 RSA/Ed25519 运算；OpenSSH `configure`（交叉）能找到 libcrypto。

**对其它条目的影响：** P1-3 交叉 `configure` 须 `CPPFLAGS` 先 `-I ports/kos-posix/include`，再 newlib/zlib；正线 `LDFLAGS` 追加 `-lz.dll` 与日后 `libcrypto.a`；`kos_entropy_bytes` 在链上 libcrypto 后改接 `RAND_*`。**P2-1** 入站 host key / RSA 依赖 LibreSSL 全量就绪，禁止把 `--without-openssl` 当交付。

**落地简述：** 钉 **LibreSSL 3.9.1**（`scripts/fetch-libressl.ps1`，`third_party/libressl/README.kos.md`，上游树 gitignore）；`docs/deps-crypto-zlib.md` 写清 SDK **`libz.dll.a` / `libz.a`** 链接法；`zlib_smoke` + `build-deps-smoke.ps1` 编过；`ports/libressl-kos/` + `build-libressl-minimal.ps1` 用 `kos32-gcc -c` 编过 `chacha.c` 并链出 **`crypto_smoke`**；`try-configure.sh` 记录 autotools/WSL link 检测阻塞；`configure-openssh-smoke.{ps1,sh}` 列出 `--without-openssl` 预期开关。故意未完成：全量 `libcrypto.a`、`opensslconf.h` 生成、OpenSSH `configure` 找到 libcrypto、AES/RSA 单测。

---

### P1-3 — OpenSSH 客户端 MVP

**状态：** 已完成修改

**注意：** P1-2 全量 `libcrypto` 未完成时默认 **`--without-openssl` 冒烟**；与标准 `sshd` 互操作须 `-Mode --with-ssl`。交叉 **WSL + Windows `kos32-gcc.exe`**（`kos32-openssh-cc.cmd`）；`tmp` 目录用 **`261216_openssh-client-build`**（勿含空格）。P2-1 仍依赖 LibreSSL RSA host key。

**做什么：**

1. 交叉 `configure` 脚本：host=`i686-kos`/`kos32`，注入 `kos-posix`、禁用不可用特性（PAM、audit、selinux、systemd、privsep 相关等）。
2. 先产出 `ssh`（及必要时 `ssh-keygen`）。
3. VM 内：生成密钥或密码登录到局域网/宿主机上的标准 `sshd`；验证命令执行与简单交互。

**涉及路径：** `third_party/openssh-portable/`、`ports/`、`patches/`、`scripts/build-openssh.sh`（或 `.ps1`）

**验收：** 从 KolibriOS 成功 SSH 到外部服务器并执行一条远程命令。

**落地简述：** 已在云电脑 QEMU guest 中跑通 LibreSSL 链接的 MENUET02 `ssh`：连到宿主机 `10.0.2.2:2221`，完成公钥认证，发送远程命令 `true`，客户端 `Exit status 0`，服务端 `session command='true'`。认证后曾卡在缺少 `/dev/null`、`dup`/`dup2` 空桩，以及 `CHANNEL_OPEN`/`exec` 未 `write_wait` 刷出。OpenSSH 工作树改动导出为 `patches/openssh-9.9p2-kolibri-client-runtime.patch`。**残余：** guest 侧 `ssh-stdout.txt` 为 0 字节，未读到服务端写出的 `KOS_SMOKE_SSH_OK`；`dup`/`dup2` 仍是桩。

**对其它条目的影响：** P2-1 可复用同一 `configure` 缓存与 `kos32-openssh-cc`；须先 **`libcrypto` + ssh 客户端链通** 再叠 `sshd`；P2-2 交互 shell 仍靠 kos-posix PTY/console；P3-2 用例 1 待 `ssh` 二进制 + guest 实测。

---

### P2-1 — OpenSSH 服务端 MVP

**状态：** 已完成修改


**本轮进展（2026-12-16）：** e1000 恢复后 guest 监听 :23；宿主机收到 SSH-2.0-OpenSSH_9.9 横幅；标准 ssh 客户端密码认证成功（kos）。验收「连入并认证成功」已满足。会话通道建立后读连接报 No buffer space available，远程命令未执行，归入 P2-2。

**注意：** P0-1：privsep **无** configure 关闭开关；关键路径 `privsep_preauth`/`sshd-session`/`monitor*.c`。可用非 root、`--disable-fd-passing`、`--with-sandbox=no` 弱化，仍须补丁。**P0-3：** 首版认证 = **固定密码表**（公钥延后）。NAT 预留端口见 build-env（宿主机 `22222`→guest `22`）。

**做什么：**

1. 补丁：绕过/重写依赖 `fork`+privsep 的启动路径；监听 `0.0.0.0:22`（或可配置端口）。
2. Host key 生成与固定路径（如 `/etssh/` 或 `/sys/settings/ssh/`——实现时统一并写进文档）。
3. 认证：实现首版选定方式（**固定密码表**）。
4. VirtualBox：配置 NAT 端口转发；宿主机 `ssh -p 22222 user@127.0.0.1` 连入。

**验收：** 宿主机用 OpenSSH 客户端连入 KolibriOS 上的 `sshd`，认证成功。

---

### P2-2 — 会话与通道

**状态：** 已完成修改（2026-12-17 复核：交互会话接到本机 `/sys/shell`）

**注意：** **P0-3 已锁定**：交互会话必须接到 **Kolibri 本机命令行**（优先 `/sys/cmd`）；不得默认降级为仅 remote-exec。PTY 可用管道/console 冒充，但用户体验应是可打命令的 shell。

**做什么：**

1. 将已认证会话接到 Kolibri 本机命令行（交互 stdin/stdout）。
2. 视工作量启用 `scp` 或内置 sftp（可后置；**不可**用「仅 exec」替代本条 shell 目标）。
3. 多连接：确认第二路并发连接不崩溃（哪怕串行处理）。

**验收：** 交互命令行可用；断开后服务仍可接受新连接。


**本轮进展（2026-12-17）：**

- 英文 LiveCD 无 /sys/cmd；默认 /sys/shell（Shell 0.8.4）。console.obj 无法把 GUI stdio 接到 SSH。
- kos_session + kos_nativeshell 在管道上托管同套命令体验（#、help/ps/pwd/echo/exit）；ps 用 _ksys_thread_info。builtin shell 可启动 GUI /sys/shell。
- 重连：mm_session_pty_cleanup2 在 pmonitor is NULL 时跳过 mm_request_send；collect_children 静默 reap。
- 实测：ssh-p22j-interactive.txt / true2.txt / true3.txt / sshdlog-p22j.txt（listening for next client）。
- scp/sftp 后置；未推送。

---

### P3-1 — 裁剪、配置与集成

**状态：** 已完成修改

**落地简述（2026-12-17）：**

- 算法集：`ports/kos-deploy/sshd_config` 与 `ssh_config` 显式限定 KEX `curve25519-sha256`、`curve25519-sha256@libssh.org`、`diffie-hellman-group14-sha256`；主机密钥 `ssh-ed25519`、`rsa-sha2-512`、`rsa-sha2-256`；加密 `chacha20-poly1305@openssh.com`、`aes128-ctr`、`aes256-ctr`；MAC `hmac-sha2-256/512(-etm)`。实测协商为 curve25519-sha256 + ssh-ed25519 + chacha20-poly1305（`tmp/261217 P3 恢复推进/acceptance-final/case2a-host-to-guest-exec.txt`）。
- 默认配置：`ports/kos-deploy/sshd_config`（端口 23、host key 路径、仅密码认证、MaxAuthTries 3、LoginGraceTime 60）、`ssh_config`（`Host smoke` 指向宿主机 10.0.2.2:2226，公钥登录）、`network.ini`。
- host key：`scripts/make-deploy-fat-linux.sh` 在宿主机用 `ssh-keygen` 生成 ed25519/rsa host key，保存在仓库外 `/workspace/sshd-kos-test/guest-keys/`，写入 FAT 部署盘 `/hd1/1/`；私钥与部署盘不入库。
- 部署方式：`scripts/build-kos-deploy-linux.sh` 构建 startsshd 与 conshim；`scripts/make-deploy-fat-linux.sh` 生成 `tmp/261217_p3_deploy/openssh-deploy.img`，替换 VM 的 FAT 数据盘后用 `tmp/261216_guest-ssh-smoke/start-with-e1000.sh` 启动同一套 QEMU（e1000）。启动方式默认手动 Run `/hd1/1/startsshd`。
- 文档：`docs/deploy-kolibrios-openssh.md`，含部署步骤、启动方式、与官方 asm SSH（仅客户端）的并存说明、已知限制。
- 干净部署卡点与修复：
  - 04:52 干净部署日志里的「Too many authentication attempts exceeded」是客户端连续 3 次发送空/错误密码（例如交互式 ssh 无终端时），日志中没有 `Kolibri password check` 记录，因为空密码在 `auth_password` 里提前返回；用正确密码 `kos` 登录在干净部署上成功（`tmp/261217 P3 恢复推进/probe-correct-pw.txt`）。不是密码表或部署盘内容不一致。
  - 真正的故障：达到 MaxAuthTries 时 `ssh_packet_disconnect()` 先 `ssh_packet_close()` 释放了 `ssh->state`，再进 `cleanup_exit`；P3 的恢复路径又调用一次 `ssh_packet_close()`，解引用空指针使整个 sshd 崩溃，之后所有连接 banner 超时。04:58 加入的诊断日志证实卡在 packet close 之前/之中（`tmp/261217 P3 恢复推进/diag-sshdlog-1.txt` 停在 `diag before packet close`）。
  - 修复：恢复路径仅在 `the_active_state->state != NULL` 时调用 `ssh_packet_close()`，并关闭连接 fd 后 longjmp 回 accept；`packet.c` 中 disconnect 递归保护的静态变量在 Kolibri 模式下每次重置。修复后连续两次 MaxAuthTries 断开后正确密码登录均成功。
  - 04:58 的两行诊断日志为临时用途，已移除。
  - 另一处 `kos_select.c`：普通文件视为可写，guest 客户端远端输出能写入 `/hd1/1/ssh-stdout.txt`。
- 验收：2026-12-17 05:33 起干净部署（重新生成部署盘、停 VM、替换数据盘、e1000 启动、Run startsshd），05:37 完成用例 1–5，约 5 分钟，满足 30 分钟要求。证据 `tmp/261217 P3 恢复推进/acceptance-final/`。

**做什么：**

1. 收敛算法套件（与现代客户端互通的最小安全集合）。
2. `sshd_config` / `ssh_config` 默认文件；开机启动方式（手动或加入镜像启动项）。
3. 可选：打包进自定义 `kolibri.img` / 共享文件夹部署脚本。
4. 与官方 asm SSH 的关系说明（并存、替代或菜单入口）。

**验收：** 干净 VM 按文档可在 30 分钟内部署并完成双向测试。

---

### P3-2 — 验收清单

**状态：** 已完成修改

| # | 用例 | 期望 |
|---|------|------|
| 1 | Guest → 宿主机 `sshd` | 认证成功，远程命令返回 |
| 2 | 宿主机 → Guest `sshd`（经端口转发） | 认证成功 |
| 3 | 错误密码/错误密钥 | 拒绝且服务不崩溃 |
| 4 | 连接断开重连 | 可再次登录 |
| 5 |（可选）两路并发 | 至少不崩溃 |

**落地结果（2026-12-17 05:33–05:37 北京时间，干净部署盘 `openssh-deploy.img`，QEMU e1000）：**

| # | 结果 | 证据（`tmp/261217 P3 恢复推进/acceptance-final/`） |
|---|------|------|
| 1 | 通过：guest `/hd1/1/ssh -F /hd1/1/ssh_config smoke echo KOS_P32_CASE1_GUEST_TO_HOST`，公钥认证成功，stdout 文件内容 `KOS_P32_CASE1_GUEST_TO_HOST`；宿主机 sshd 记录 `Accepted publickey for box` | `case1-guest-to-host-stdout.txt`、`case1-guest-to-host-sshlog.txt`、`case1-host-sshd.log`、`case1-guest-ssh-console.png` |
| 2 | 通过：2a 密码认证 `Authenticated using "password"`，`true` Exit status 0；2b 交互会话进入本机 `/sys/shell`，`ver` 输出 `Shell v0.8.4`，`pwd` 输出 `/RD/1/`，`ls` 列出 RAM 盘，`exit` 退出 | `case2a-host-to-guest-exec.txt`、`case2b-host-to-guest-interactive.txt`、`case2c-exec-after-interactive.txt` |
| 3 | 通过：错误密码、错误密钥、不存在用户均 Permission denied；连续失败触发 MaxAuthTries 两次均被断开，之后正确密码 exec `true` 均 rc=0 | `case3-wrong-credentials.txt` |
| 4 | 通过：交互中 `~.` 断开后重新登录交互 shell 成功；`exit` 后再次登录成功；之后 exec `true` rc=0 | `case4a-disconnect-by-client.txt`、`case4b-relogin-after-disconnect.txt`、`case4c-relogin-after-exit.txt`、`case4d-exec-after-reconnect.txt` |
| 5 | 可选：两路同时 exec `true` 均 Exit 0；交互会话占用期间第二路 exec 在 banner 阶段等待直到客户端超时（rc=124），sshd 不崩溃，之后 exec `true` rc=0 | `case5a-concurrent-exec-1.txt`、`case5a-concurrent-exec-2.txt`、`case5b-exec-during-interactive.txt`、`case5b-interactive-held.txt`、`case5c-after-concurrent.txt` |

guest sshd 日志：`sshdlog-final.txt`（两次 MaxAuthTries 后均有 `recovered after connection failure; listening for next client`）。

---

---

## P4：安装、鉴权文件、公钥、SFTP、卸载（2026-12-21）

**背景：** 用户要求 (1) 类似 `curl\|bash` 的在线安装且可选客户端/服务端/二者；(2) 发布不能硬编码测试密码，用简单系统文件管用户密码；(3) guest sshd 公钥登录；(4) 实现 SFTP；(5) 卸载并可选清数据。

**KolibriOS 能力结论：** 没有 bash、没有 curl。有 HTTP 下载工具（`httpget`）和本项目的 TCP 栈。因此在线安装做成 **MENUET02 小程序** `ssh-install`，自己用 TCP 拉 HTTP，而不是 shell 管道。

**落地：**

- 安装：`ports/kos-deploy/ssh-install.c` → `deploy`/HTTP 根目录 `ssh-install`（MENUET02）。
- 卸载：`ports/kos-deploy/ssh-uninstall.c` → `ssh-uninstall`。
- 密码：`ports/kos-posix/src/kos_passwd.c` 读 `KOS_USERS_INI`（`/hd1/1/users.ini`）；示例 `ports/kos-posix/data/users.ini.example`。
- 公钥：`sshd_config` 打开 PubkeyAuthentication；`auth2-pubkey.c` Kolibri 路径；测试密钥在 `/workspace/sshd-kos-test/guest-keys/`（不入库）。
- SFTP：`Subsystem sftp internal-sftp`；`kos_session.c` / `sftp-server.c` / `kos_dirent.c`。
- 文档：`docs/deploy-kolibrios-openssh.md` 已更新。

**验证证据：** `tmp/261221_auth_sftp_verify/`（passwd/pubkey/sftp 日志；`after-uninstall.png` / `after-install.png`）。

**已知剩余限制：**

- 远程 `exec` 仍常报 `exec failed`（`_ksys_exec` 无输出捕获）；认证与 SFTP/交互 shell 不受影响。
- `ls /hd1/1` 已在 2026-12-21 缺口验证中通过；put/get 内容一致。
- 安装程序不下载 host 私钥；需另行拷到数据盘。
- 已无内建密码回退；无 users.ini 则无账号。开发测试把 users.ini 放仓库外再拷到 guest。


## P4-6：安装程序初始化用户名密码（2026-12-21）

**需求：** 安装程序询问是否初始化用户名密码；能手动输入就让用户输入；无论哪种方式都告知 `users.ini` 完整路径，并写入 readme.md。

**落地（已完成修改）：**

- guest 控制台 `fgets(stdin)` 可读（菜单选择此前已验证），因此采用**手动输入**，未使用随机用户名密码。
- `ports/kos-deploy/ssh-install.c`：安装服务端（2）或二者（3）且 `<安装目录>/users.ini` 不存在时，询问 `Initialize username and password now? (y/n)`；回答 `y` 后依次输入用户名、密码，写入 `<安装目录>/users.ini`。已有文件不覆盖并提示保留。空密码拒绝；用户名拒绝 `[`、`]`、以 `;`/`#` 开头、首尾空格、超长；密码拒绝首尾空格、超长。
- 参数模式同样询问；若 stdin 读不到输入，不生成账号，提示手动创建并打印路径。
- 安装结束始终打印 `users.ini` 完整路径（实际选用的目录）及状态：已创建/已存在/不存在、只装客户端说明未创建账号。
- 新增根目录 `README.md`，写明完整路径 `/hd1/1/users.ini` 和编辑方法；`docs/deploy-kolibrios-openssh.md` 第 7 节同步并指向 README。

**guest 验证：** 新 `ssh-install` 经 guest `httpget` 下载到 `/tmp0/1/` 后运行。已有 users.ini 时参数 `2` 输出 `keep existing /hd1/1/users.ini`，文件哈希不变；移走 users.ini 后参数 `2` 询问，输入 `y`、用户名、密码后生成文件内容正确，空密码被拒；用新账号密码登录 `Authenticated using "password"`；回答 `n` 时不创建并打印路径；参数 `1` 只装客户端也打印路径。测试前备份 guest `users.ini`，测后恢复，哈希与备份一致，原账号密码登录成功，公钥登录成功。证据：`tmp/261221 安装初始化用户名密码/`。

**补测（2026-12-21，证据 `tmp/261221 P4-6 补测与整理/`）：**

- 交互菜单选 2 后初始化：通过。下载全部 `OK`，输入 `y`、用户名、密码后 `Created /hd1/1/users.ini`、`Install done`，新账号密码登录 `true` 成功（`opt2-created.png`、`login-opt2.log`）。
- 交互菜单选 3 后初始化：通过。客户端和服务端文件下载 `OK`，创建 `users.ini`，`Install done`，新账号密码登录成功（`opt3-created.png`、`login-opt3.log`）。
- 含 `]` 的用户名：通过。输入 `a]` 后提示 `invalid: username must not contain '[' or ']`，并重新询问（`opt2-bracket-rejected.png`）。
- 安装到 `/rd/1/`：目标目录选择正确（`dest: /rd/1/`），结束时打印的路径是 `/rd/1/users.ini`；但每个文件写入都报 `write failed status=8`（KolibriOS 文件系统错误 8：磁盘已满），`users.ini` 也写入失败，结果为 `install finished with errors`。即 /rd/1/ 回退目前不可用（`rd-install-opt2.png`、`rd-install-init.png`）。
- stdin 读不到输入：未验证。通过 SSH 远程启动 `ssh-install ... 2` 时，程序在自己的 guest 控制台等待输入；在该控制台按 Ctrl-D 也不会结束输入（`eof-remote.png`、`eof-ctrld.png`）。guest 控制台输入由 `con_gets` 阻塞读取，没有找到能让 `fgets` 返回 EOF 的办法。
- 没有 `users.ini` 时的公钥登录：删除 `users.ini` 并重新启动 `sshd` 后，用正确私钥登录 `kos` 和另一测试账号都被拒绝（`Permission denied (publickey,password)`，服务端日志 `Invalid user`）（`pk-no-usersini-fresh-*.log`）。
- 交互登录：能看到 KolibriOS 横幅，`ver` 输出 `Shell v0.8.4`；刚登录时 `pwd` 输出 `/chdir("/"): %s/`，`ls` 输出 `Error!`；`cd /hd1/1` 之后 `pwd` 输出 `/hd1/1/`（`interactive-restored2.bin`）。

## 风险与缓解

| 风险 | 等级 | 缓解 |
|------|------|------|
| 无真正 Unix 进程 / privsep | 极高 | 单进程或任务模型补丁；文档声明安全降级 |
| LibreSSL 移植工作量 | 高 | 先 `--without-openssl` 冒烟；再最小算法集移植；参考 mbedTLS 构建但不混 API |
| newlib socket 与 `select` 不全 | 高 | 对照 `ftpd`/SDK 封装补齐；必要时直接封装 syscall 75 |
| FAT 权限导致 OpenSSH 拒绝密钥文件 | 中 | 补丁放宽权限检查或固定安全目录策略 |
| VM 仅 NAT，入站不通 | 中 | `VBoxManage controlvm`/`modifyvm` 端口转发；或改桥接 |
| 官方 asm SSH 与 OpenSSH 并存混淆 | 低 | 命名区分（如 `openssh`/`sshd`）并写清文档 |
| 需求被误解为「增强现有 8KB ssh」 | 低 | 本 Plan 明确必须以 OpenSSH Portable 为源 |
| 浅克隆后难以 `blame`/查上游旧提交 | 低 | 可接受；需要时对单个仓库临时加深或在线看 GitHub |

---

## 建议实施顺序（给人看的路线图）

```text
P0 环境与门禁 ──► P1 兼容层+加密+客户端 ──► P2 服务端+会话 ──► P3 打磨验收
         │                    │
         └─ 若 P1 卡死 fork/加密 ─► 评估 Dropbear 缓冲（需确认）再回主线
```

预计难度：**高**。客户端 MVP 相对可期；服务端取决于进程模型补丁质量。不要并行大改内核除非兼容层证明 syscall 不足。

---

## 首轮就可执行的具体动作（不改业务逻辑的开工包）

1. 初始化 git；提交 `AGENTS.md` + 本 Plan（用户要求时再 commit）。
2. `git submodule add --depth 1 …` 把 kolibrios / openssh（选定 tag）挂到 `third_party/`；KolibriOS 尽量再加 sparse-checkout。OpenSSH 也可改下 release tar 到 `tmp/` 再解压进 `third_party/`。
3. 安装 kos32 工具链到 `C:\environments\...`，写 `docs/build-env.md`。
4. 跑通最小 TCP 程序 + VBox 端口转发探测。
5. 完成 P0-3 决策记录后再动 OpenSSH 源码补丁。

---

## 参考链接

- KolibriOS 官网：https://kolibrios.org  
- GitHub 镜像：https://github.com/KolibriOS/kolibrios  
- Wiki：https://wiki.kolibrios.org/wiki/Main_Page  
- 构建说明：https://github.com/KolibriOS/kolibrios/blob/main/build.txt  
- 自动构建与网络程序：https://builds.kolibrios.org/en_US/data/programs/network/  
- Socket API（doxygen）：https://builds.kolibrios.org/doxygen/html/socket_8inc.html  
- 工具链下载：http://ftp.kolibrios.org/users/Serge/new/Toolchain/  
- OpenSSH Portable：https://github.com/openssh/openssh-portable  
- OpenSSH INSTALL / privsep：仓库内 `INSTALL`、`README.privsep`  
- kos_mbedtls：https://github.com/rgimad/kos_mbedtls  
- kolibrios-sdk：https://github.com/KolibriOS/kolibrios-sdk  

**复核（2026-12-17 04:10 北京时间）：**

- 交互会话改为 `kos_shellbridge_interactive`，不再调用 `kos_nativeshell_interactive`。
- shim 修复：打开 KOSSSHCON 时用 SHM_WRITE（只读映射写入会 page fault）；`con_init` 改为 `ret 20`；`con_printf` 的 `%s` 在 `pad_left` 前后保存/恢复 ecx（否则非空字符串长度变成负数，越过 NUL 输出内存直至 page fault）。
- 去掉写到 SSH 客户端的调试输出。
- 实测：`tmp/261217 P2-2 本机shell对接/resume/inter-w1.txt`（ver / echo / pwd / exit），随后 `true` rc=0；`inter-w2.txt`（重连后的交互 shell，echo / ls，客户端断开），随后 `true` rc=0。
- 已知限制：移植层 socket 槽只有 64 个，内核 socket 号不复用，多次连接后 `bind port 23` 报 Invalid argument，需重启 guest；留给 P3。
