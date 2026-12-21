# KolibriOS OpenSSH 部署说明

适用于云电脑上的 QEMU 虚拟机 `/workspace/kolibrios-vm`（官方英文 LiveCD `0.7.7.0-9279`，网卡 **e1000**，user/SLIRP 网络）。
不重做 ISO，不另建虚拟机。部署介质是挂在 IDE index 1 的 FAT16 数据盘，guest 中路径为 **`/hd1/1/`**。

相关文件：

| 文件 | 作用 |
|------|------|
| `ports/kos-deploy/sshd_config` | sshd 默认配置（端口 23、host key 路径、认证、算法集） |
| `ports/kos-deploy/ssh_config` | ssh 客户端默认配置（`Host smoke` 指向宿主机 sshd） |
| `ports/kos-deploy/startsshd.c` | 启动器：`sshd -f /hd1/1/sshd_config -E /hd1/1/sshdlog.txt -e` |
| `ports/kos-deploy/network.ini` | QEMU user 网络静态地址 `10.0.2.15`，网关 `10.0.2.2` |
| `scripts/build-kos-deploy-linux.sh` | 构建 `startsshd`、`conshim`、`ssh-install`、`ssh-uninstall`，并同步到 HTTP 根目录 `/workspace/kolibrios-deploy/` |
| `scripts/make-deploy-fat-linux.sh` | 生成部署数据盘 `tmp/261217_p3_deploy/openssh-deploy.img` |
| `ssh-install` / `ssh-uninstall` | guest 内的在线安装 / 卸载程序，见第 7 节 |
| `README.md`（仓库根目录） | `users.ini` 的完整路径、安装时初始化和修改方法 |

## 1. 算法集

与现代 OpenSSH 客户端（Debian 13 的 OpenSSH 10.0）互通的最小安全集合，写在两个默认配置里：

| 类别 | 允许 |
|------|------|
| 密钥交换 | `curve25519-sha256`、`curve25519-sha256@libssh.org`、`diffie-hellman-group14-sha256` |
| 主机密钥算法 | `ssh-ed25519`、`rsa-sha2-512`、`rsa-sha2-256` |
| 加密 | `chacha20-poly1305@openssh.com`、`aes128-ctr`、`aes256-ctr` |
| MAC | `hmac-sha2-256-etm@openssh.com`、`hmac-sha2-512-etm@openssh.com`、`hmac-sha2-256`、`hmac-sha2-512` |

去掉了 SHA-1 的 `ssh-rsa` 签名、`hmac-sha1`、CBC 模式和 SHA-1 的 DH 组。
不配置时 OpenSSH 9.9 的编译默认值也已经不含 `ssh-rsa`，但默认 MAC 列表仍含 `hmac-sha1`，所以用配置文件显式收敛。

## 2. 认证与 host key

- **密码：** guest `/hd1/1/users.ini`（**必须**；缺失则无账号，密码登录失败，不再回退内建 kos/kolibri）。示例见仓库 `ports/kos-posix/data/users.ini.example`（`password=CHANGE_ME`）。真实测试密码只放在仓库外，例如 `/workspace/sshd-kos-test/guest-keys/users.ini`。
- **公钥：** `PubkeyAuthentication yes`，`AuthorizedKeysFile /hd1/1/authorized_keys`，`StrictModes no`（KolibriOS 无 Unix 权限位）。公钥登录不检查 `users.ini` 里的密码，但用户必须在 `users.ini` 中存在；没有 `users.ini` 时，正确的私钥也会被拒绝。
- **Root：** `PermitRootLogin no`。
- **Host key：** 由 `scripts/make-deploy-fat-linux.sh` 在宿主机生成后放入部署盘；**私钥不入库**。安装程序 `ssh-install` 也不会下载 host 私钥。
- **SFTP：** `Subsystem sftp internal-sftp`（无需单独的 `sftp-server` 可执行文件）。

## 3. 部署步骤（干净启动的 VM，目标 30 分钟内完成双向测试）

宿主机准备：

```bash
cd /workspace/KolibriOS-OpenSSH-project
# 1) 生成部署数据盘（含 ssh、sshd、startsshd、conshim、配置、host key、客户端测试密钥）
bash scripts/make-deploy-fat-linux.sh

# 2) 宿主机 sshd（仅监听 127.0.0.1:2226，公钥登录，用户 box）
#    配置与 host key 在 /workspace/sshd-kos-test/openssh-host/；
#    authorized_keys 需包含 /workspace/sshd-kos-test/guest-keys/id_kos.pub
/usr/sbin/sshd -f /workspace/sshd-kos-test/openssh-host/sshd_config \
  -E /workspace/sshd-kos-test/openssh-host/sshd.log

# 3) 停掉同一套 VM，把部署盘放到 VM 挂载的数据盘路径，再用 e1000 启动脚本开机
/workspace/kolibrios-vm/scripts/stop.sh
cp tmp/261216_guest-ssh-smoke/ssh-fat.img tmp/261217_p3_deploy/ssh-fat.before-p3.img   # 备份
cp tmp/261217_p3_deploy/openssh-deploy.img tmp/261216_guest-ssh-smoke/ssh-fat.img
bash tmp/261216_guest-ssh-smoke/start-with-e1000.sh
```

guest 内（LiveCD 启动后 RAM 盘是干净的）：

1. 网络：LiveCD 默认 `network.ini` 是自动获取。若提示未联网，在 Shell 中执行
   `cp /hd1/1/network.ini /sys/settings/network.ini`，再运行 `/sys/network/@zeroconf`。
2. 启动 sshd：Menu → Run，输入 `/hd1/1/startsshd`。sshd 监听 `0.0.0.0:23`，日志写 `/hd1/1/sshdlog.txt`。
   首次交互登录时 sshd 会把 `/hd1/1/conshim` 安装为 `/sys/lib/console.obj`（原库保存为 `/sys/lib/congui.obj`）。
3. 宿主机 → guest：
   ```bash
   ssh -p 2223 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null kos@127.0.0.1
   ```
   密码或公钥均可（见 `sshd_config`）。交互登录进入本机 `/sys/shell`。
   远程命令：`ssh -p 2223 ... kos@127.0.0.1 true` 成功。远程命令不经过 shell，而是当作 KolibriOS 程序启动，所以 `echo` 这类命令会失败（见第 6 节）。
   SFTP：`sftp -P 2223 kos@127.0.0.1`（`internal-sftp`）。
   公钥文件放在 guest `/hd1/1/authorized_keys`；用户密码在 `/hd1/1/users.ini`。
4. guest → 宿主机：Menu → Run，输入
   ```text
   /hd1/1/ssh -F /hd1/1/ssh_config -E /hd1/1/sshlog.txt smoke echo KOS_GUEST_TO_HOST
   ```
   远端输出写到 `/hd1/1/ssh-stdout.txt`（客户端 `dup` 仍是桩，会话输出走独立文件），客户端日志在 `/hd1/1/sshlog.txt`。
   停 VM 后在宿主机用 `mcopy -i tmp/261216_guest-ssh-smoke/ssh-fat.img ::/ssh-stdout.txt -` 读回。

## 4. 启动方式

- 默认**手动启动**：每次开机后 Run `/hd1/1/startsshd`。
- 开机自动启动（可选，当次有效）：把 `/hd1/1/startsshd` 复制到 RAM 盘并在 `/sys/settings/autorun.dat` 末尾加一行 `/hd1/1/startsshd "" 0`。
  `/sys` 在 LiveCD 上是 RAM 盘，重启后丢失；要持久化需改 `kolibri.img`，属于重做镜像，本阶段不做。
- 重启 sshd：结束名为 `sshd` 的进程后再次 Run `/hd1/1/startsshd`，或直接复位 guest。

## 5. 与官方 asm SSH 的关系

- 官方 `programs/network/ssh`（版本串 `SSH-2.0-KolibriOS_SSH_0.12`）**只有客户端**，没有服务端；只支持密码认证、`diffie-hellman-group-exchange-sha256` 和 RSA 主机密钥，详见 `docs/baseline.md`。
- 本项目交付的是 OpenSSH 9.9p2 的 `ssh` 客户端和 `sshd` 服务端，二者定位不同：官方 asm ssh 适合在 Kolibri 图形控制台里做简单交互登录；本项目提供服务端入站和标准 OpenSSH 算法/认证。
- **并存**：官方英文 LiveCD 的 `/sys/network/` 没有自带 asm `ssh`，本项目文件放在数据盘 `/hd1/1/ssh`、`/hd1/1/sshd`，路径不冲突。若某个镜像自带 `/sys/network/ssh`，也不要覆盖它；需要区分时可把本项目客户端改名为 `openssh`。
- 不替代、不修改官方程序，也不加入菜单入口（菜单在 RAM 盘里，重启即失）。

## 6. 已知限制

- 无 privsep、无完整 Unix 用户/权限体系。发布用密码放在 guest 的 `/hd1/1/users.ini`（INI；**无此文件则无账号**）。仓库只含 `users.ini.example`（`CHANGE_ME`）。
- 移植层 socket 槽按内核 socket 号索引，只有 64 个，且观察到内核 socket 号不复用；同一 sshd 进程处理几十次连接后可能无法再 `bind`/识别新 socket。出现 `bind port 23: Invalid argument` 时复位 guest 并重新启动 sshd。
- guest 客户端的远端 stdout 落到 `/hd1/1/ssh-stdout.txt`，不显示在 Kolibri 控制台；`dup`/`dup2` 仍是桩。
  P3-1 修复：`kos_select.c` 原先对普通文件不报 POLLOUT，导致远端输出一直不写入 sink、客户端不退出；现普通文件视为可写。
- sshd 是单进程：P3 之前，某个连接上发生 fatal（例如客户端只接受 `ssh-rsa`、只用 CBC，或在 banner 阶段直接断开）会让整个 sshd 退出。
  P3 改为 `setjmp`/`longjmp` 回到 accept 循环，关闭该连接后继续监听。
  P3 修复：`ssh_packet_disconnect()`（认证失败次数达到 `MaxAuthTries`、协议错误等）在调用 `cleanup_exit` 前已经 `ssh_packet_close()` 并释放 packet 状态，
  恢复路径再次 `ssh_packet_close()` 会解引用空指针使整个 sshd 崩溃，之后所有连接都 banner 超时。现在只在 packet 状态仍存在时关闭，并关闭连接 fd 后回到 accept。
  另外 `ssh_packet_disconnect()` 的递归保护静态变量在单进程模式下会让第二次 disconnect 变成直接断开，已在 Kolibri 模式下每次重置。
- sshd 一次只处理一个连接。交互会话期间到来的第二个连接会在队列里等到 banner 超时；两路同时发起的远程命令都能成功（串行处理）。
- LoginGraceTime 依赖的 `setitimer`/SIGALRM 在移植层是空实现，所以连上后一直不发客户端 banner 的连接（例如只做 TCP 探测）会一直占住 sshd，直到对端关闭。
  已观察到：这类连接如果在**没有读取**服务端 banner 的情况下关闭，Kolibri TCP 栈上阻塞的 `recv` 不会返回，sshd 会一直卡住，需要复位 guest 并重新 Run `/hd1/1/startsshd`。
  读取了 banner 再关闭的探测连接可以正常恢复。测试时不要用不读 banner 的 TCP 探测去连 2223。
- 密码认证：只读 `/hd1/1/users.ini`（或 `/sys/settings/ssh/users.ini`）。**无文件则拒绝密码登录**（无硬编码回退）。空密码字段表示禁用该账号。连续失败 `MaxAuthTries`（默认 3）次会被断开。
- 远程 `exec`：`true` 为兼容特例直接成功；`echo` 等按 Kolibri 程序路径 `_ksys_exec`，无独立 echo 可执行文件时会 `exec failed: echo (status -5)`，属预期而非回归。交互登录仍进本机 `/sys/shell`。
- 交互 shell 命令（2026-12-21 复测）：能看到 KolibriOS 横幅，`ver` 输出 `Shell v0.8.4`；刚登录时 `pwd` 输出 `/chdir("/"): %s/`，`ls` 输出 `Error!`；执行 `cd /hd1/1` 后 `pwd` 输出 `/hd1/1/`。12 月 17 日验收时 `pwd` 输出的是 `/RD/1/`。
- 公钥认证：`PubkeyAuthentication yes`，公钥文件 `/hd1/1/authorized_keys`（OpenSSH 格式，一行一把钥匙）。KolibriOS 无文件权限位，`StrictModes no`。用户必须在 `users.ini` 中存在。修改 `users.ini` 后需重启 `sshd`；如果在 `sshd` 运行期间删掉 `users.ini`，已加载过的用户仍可能通过公钥登录。
- 安装到 `/rd/1/`：没有 `/hd1/1/` 时 `ssh-install` 选择 `/rd/1/`，但实测写入报 `write failed status=8`（磁盘已满），文件没有写入，安装以 `install finished with errors` 结束。请使用数据盘 `/hd1/1/`。
- 安装程序读不到输入：代码在 `fgets(stdin)` 返回失败时不创建 `users.ini` 并提示手动创建。guest 控制台的输入会一直等待，远程启动安装程序也不会给它的控制台送入 EOF，因此这个分支在 guest 中没有触发过。
- 客户端没有 DNS，目标主机写 IPv4 地址。
- 交互 shell 同一时刻只支持一路 `/sys/shell` 会话；第二路交互会收到提示，远程命令执行不受影响。
- SFTP 已启用（`Subsystem sftp internal-sftp`）。已验证 `ls /`、`ls /hd1/1`、put/get 内容一致（2026-12-21）。列表中部分文件名显示为大写，这是 FAT 文件系统的表现。
- scp 未单独验收（未编/未部署独立 `scp` 客户端到 guest）。

## 7. 在线安装与卸载

KolibriOS **没有** bash，也 **没有** curl，不能原样使用 `curl … | bash`。等价做法是：

1. 宿主机用 nginx（本环境 `/workspace/nginx-kos`，端口 **8088**，根目录 `/workspace/kolibrios-deploy`）提供 MENUET02 二进制与配置；
2. guest 先设法得到很小的 `ssh-install`（数据盘预置、LiveCD 外的 FAT、或系统自带 `httpget` 拉一次）；
3. 在 guest 里 Run：

```text
/hd1/1/ssh-install
/hd1/1/ssh-install http://10.0.2.2:8088/
/hd1/1/ssh-install http://10.0.2.2:8088/ 3
```

菜单/第三参数：`1` 仅客户端（`ssh`、`ssh_config`），`2` 仅服务端（`sshd`、`startsshd`、`conshim`、`sshd_config`、`users.ini.example`），`3` 二者。**不会**下载 host 私钥；请自行把 `ssh_host_*` 拷到安装目录。若已有 `users.ini`，安装程序不会覆盖它。

**用户名密码文件的完整路径：`/hd1/1/users.ini`**（详见仓库根目录 [`README.md`](../README.md)）。安装服务端或二者时，若该文件不存在，`ssh-install` 会询问是否初始化用户名密码；回答 `y` 后输入用户名和密码，写入 `/hd1/1/users.ini`。已有文件不会被覆盖。安装结束时总会打印这个完整路径，包括只装客户端、选择不初始化和已有文件被保留的情况。以后修改账号就编辑 `/hd1/1/users.ini`。

卸载：

```text
/hd1/1/ssh-uninstall
/hd1/1/ssh-uninstall 1
/hd1/1/ssh-uninstall 3 1
```

第一参数：`1` 客户端、`2` 服务端、`3` 二者。第二参数非 0 时额外删除 `users.ini`、`authorized_keys`、host key、日志等数据文件。`ssh-uninstall` 自身默认保留。

### 7.1 guest 验证摘录（2026-12-21）

- 安装：参数 `1`/`2`/`3`；交互菜单可选后 `0` quit（`tmp/261221_gap_verify/install-menu-view.png`）。从交互菜单选 `2` 或 `3` 后，下载全部显示 `OK`，并完成用户名密码初始化，显示 `Install done`；新建账号密码登录 `true` 成功（`tmp/261221 P4-6 补测与整理/opt2-created.png`、`opt3-created.png`）。含 `]` 的用户名 `a]` 被拒绝并重新询问（`opt2-bracket-rejected.png`）。
- 没有 `/hd1/1/` 时从 `/tmp0/1/ssh-install` 运行：`dest: /rd/1/`，但所有写入 `status=8`（`rd-install-opt2.png`、`rd-install-init.png`）。
- 卸载：`ssh-uninstall 1`（仅客户端）、`2`（仅服务端）、`3 1`（二者+清数据）。清数据后 FAT 上 users.ini/authorized_keys/host key/ssh/sshd 均消失（`fat-after-wipe.txt`）；已恢复。
- 无 users.ini：`kos`/`kolibri` → Permission denied；有文件 → Authenticated using password。
- SFTP：`ls /hd1/1` 列出文件；put/get 字节一致。
- `true` Exit 0；交互 shell 见 KolibriOS 横幅；`echo` → exec failed status -5（非 shell 内建路径）。

