# KolibriOS OpenSSH 移植

![vibe coding project logo](https://miner-banner.firok.space/svg_achievement?&rid=129&t=Vibe%20Coding%20Project&tf=Microsoft%20Yahei&st=Built%20with%20Grok%20Bot&stf=Microsoft%20Yahei)

把 OpenSSH 9.9p2 移植到 KolibriOS，提供 `ssh` 客户端和 `sshd` 服务端（MENUET02 可执行文件），以及安装程序 `ssh-install` 和卸载程序 `ssh-uninstall`。

详细部署步骤见 [`docs/deploy-kolibrios-openssh.md`](docs/deploy-kolibrios-openssh.md)。

## 登录用户名和密码：users.ini

`sshd` 的密码登录账号保存在 guest 的一个 INI 文件里。**完整路径：**

```text
/hd1/1/users.ini
```

- `sshd` 先读 `/hd1/1/users.ini`，没有时再读 `/sys/settings/ssh/users.ini`。两个都没有时，没有任何账号，密码登录和公钥登录都会失败。
- 没有数据盘 `/hd1/1/` 时，安装程序会把目标目录选为 `/rd/1/`。但实测 `/rd/1/`（内存盘）写入时报 `write failed status=8`（磁盘已满），`ssh`、`sshd` 等文件和 `users.ini` 都没有写进去，安装以 `install finished with errors` 结束；而且 `sshd` 本来也不读 `/rd/1/users.ini`。正式使用请准备数据盘 `/hd1/1/`。

### 安装时初始化

安装服务端（选项 `2`）或客户端+服务端（选项 `3`）时，如果 `/hd1/1/users.ini` 还不存在，`ssh-install` 会询问：

```text
Initialize username and password now? (y/n)
```

回答 `y` 后，按提示输入用户名和密码，安装程序会写入 `/hd1/1/users.ini`。输入的字符会显示在屏幕上。如果 `/hd1/1/users.ini` 已经存在，安装程序不会覆盖它，会提示已保留。安装结束时，无论是否初始化、是否只装客户端，都会打印 `users.ini` 的完整路径。

用参数指定安装选项时（例如 `/hd1/1/ssh-install http://10.0.2.2:8088/ 2`）也会询问。从交互菜单选 `2` 或 `3` 时同样会询问。

限制：

- 用户名最长 31 个字符，不能含 `[`、`]`，不能以 `;` 或 `#` 开头，首尾不能有空格。
- 密码最长 63 个字符，不能为空（空 `password=` 表示禁用该账号），首尾不能有空格。

### 以后修改用户名和密码

用 KolibriOS 的文本编辑器（例如 TINYPAD）打开 `/hd1/1/users.ini`，按下面的格式编辑后保存：

```ini
[username]
password=yourpassword
uid=1000
gid=1000
home=/hd1/1
shell=/sys/shell
```

- 段名 `[username]` 就是登录用户名，`password=` 后面就是密码。
- 每个账号一个段，可以写多个账号。
- 以 `;` 或 `#` 开头的行是注释。
- 把 `password=` 留空会禁用该账号。
- 密码以明文保存，请妥善保管这个文件。
- 修改后请重新启动 `sshd`（`/hd1/1/startsshd`），让它重新读取文件。

示例文件见 `ports/kos-posix/data/users.ini.example`（其中密码是占位的 `CHANGE_ME`）。

公钥登录使用 `/hd1/1/authorized_keys`（OpenSSH 格式，一行一把公钥），不检查 `users.ini` 里的密码；但登录用户必须在 `users.ini` 中存在。`users.ini` 缺失时，即使用正确的私钥，公钥登录也会被拒绝（`Permission denied`）。修改 `users.ini` 或 `authorized_keys` 后要重启 `sshd`，否则正在运行的 `sshd` 可能仍按旧内容判断。

## 安装与卸载

KolibriOS 没有 bash 和 curl，所以在线安装做成了 guest 里的 MENUET02 程序 `ssh-install`，它通过 HTTP 从宿主机下载文件（默认 `http://10.0.2.2:8088/`）。

```text
/hd1/1/ssh-install                              显示菜单
/hd1/1/ssh-install http://10.0.2.2:8088/ 3      用参数直接选
```

| 选项 | 内容 |
|------|------|
| `1` | 只装客户端：`ssh`、`ssh_config` |
| `2` | 只装服务端：`sshd`、`startsshd`、`conshim`、`sshd_config`、`users.ini.example` |
| `3` | 客户端和服务端 |
| `0` | 退出 |

- 安装程序**不会**下载 host key（`ssh_host_*`）。启动 `sshd` 前要自己把 host key 放到 `/hd1/1/`。
- 已有的 `users.ini` 不会被覆盖。

卸载：

```text
/hd1/1/ssh-uninstall          显示菜单
/hd1/1/ssh-uninstall 2        只卸载服务端
/hd1/1/ssh-uninstall 3 1      卸载客户端和服务端，并删除数据文件
```

第一个参数：`1` 客户端、`2` 服务端、`3` 二者。第二个参数非 0 时，额外删除 `users.ini`、`authorized_keys`、host key、日志等数据文件。`ssh-uninstall` 自身默认保留。

## 使用

- `sshd` 需要手动启动：Menu → Run，输入 `/hd1/1/startsshd`。它监听 guest 的 23 端口，本环境的 QEMU 把它转发到宿主机 `127.0.0.1:2223`。
- 宿主机登录 guest：`ssh -p 2223 kos@127.0.0.1`。交互登录进入 KolibriOS 本机的 `/sys/shell`。
- SFTP：`sftp -P 2223 kos@127.0.0.1`，可以列目录、上传和下载。

## 已知限制

- 远程命令不经过 shell。远程命令会被当作 KolibriOS 程序启动，所以 `ssh ... echo hi` 会失败（`exec failed: echo (status -5)`）；`true` 是特例，直接成功。
- 交互会话里 `ver` 有正常输出；刚登录时 `pwd` 输出 `/chdir("/"): %s/`、`ls` 输出 `Error!`，执行 `cd /hd1/1` 之后 `pwd` 才输出 `/hd1/1/`（2026-12-21 实测）。
- 密码以明文保存在 `users.ini`。
- `sshd` 是单进程，一次只处理一个连接；某些异常断开可能让它卡住，需要复位 guest 后重新运行 `startsshd`。
- 更多限制见部署文档第 6 节。
