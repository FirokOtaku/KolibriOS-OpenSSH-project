# KolibriOS OpenSSH 部署说明（P3-1）

适用于云电脑上的 QEMU 虚拟机 `/workspace/kolibrios-vm`（官方英文 LiveCD `0.7.7.0-9279`，网卡 **e1000**，user/SLIRP 网络）。
不重做 ISO，不另建虚拟机。部署介质是挂在 IDE index 1 的 FAT16 数据盘，guest 中路径为 **`/hd1/1/`**。

相关文件：

| 文件 | 作用 |
|------|------|
| `ports/kos-deploy/sshd_config` | sshd 默认配置（端口 23、host key 路径、认证、算法集） |
| `ports/kos-deploy/ssh_config` | ssh 客户端默认配置（`Host smoke` 指向宿主机 sshd） |
| `ports/kos-deploy/startsshd.c` | 启动器：`sshd -f /hd1/1/sshd_config -E /hd1/1/sshdlog.txt -e` |
| `ports/kos-deploy/network.ini` | QEMU user 网络静态地址 `10.0.2.15`，网关 `10.0.2.2` |
| `scripts/build-kos-deploy-linux.sh` | 构建 `startsshd` 与 `conshim` |
| `scripts/make-deploy-fat-linux.sh` | 生成部署数据盘 `tmp/261217_p3_deploy/openssh-deploy.img` |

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

- sshd 认证为首版**固定密码表**（编译在 `ports/kos-posix/src/kos_passwd.c`）：用户 `kos`，开发用密码见该文件。仅供测试，不能暴露到不可信网络。
- 服务端不开公钥登录（`PubkeyAuthentication no`）。guest 客户端访问宿主机时用公钥。
- host key：`/hd1/1/ssh_host_ed25519_key`、`/hd1/1/ssh_host_rsa_key`，由 `make-deploy-fat-linux.sh` 在宿主机用 `ssh-keygen` 生成，保存在仓库外 `/workspace/sshd-kos-test/guest-keys/`。**私钥不入库**，部署镜像也不入库。
- KolibriOS 没有 `ssh-keygen` 移植版，所以不在 guest 内生成 host key。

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
   输入 `kos` 的密码后进入 KolibriOS 本机 `/sys/shell`（横幅 `KolibriOS v0.7.7.0+...`、`Type 'help' for help`）。
   远程命令：`ssh -p 2223 ... kos@127.0.0.1 true`。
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

- 无 privsep、无 Unix 用户体系；密码表为明文开发配置。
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
- 密码认证：用户 `kos` 的开发用密码见 `ports/kos-posix/src/kos_passwd.c`。客户端不带密码（例如交互式 `ssh` 在无终端时发送空密码）连续失败 `MaxAuthTries`（默认配置为 3）次会被断开，这是正常拒绝，不是服务故障。
- 客户端没有 DNS，目标主机写 IPv4 地址。
- 交互 shell 同一时刻只支持一路 `/sys/shell` 会话；第二路交互会收到提示，远程命令执行不受影响。
- scp/sftp 未启用。
