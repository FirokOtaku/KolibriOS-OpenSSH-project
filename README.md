# KolibriOS OpenSSH 移植

把 OpenSSH 9.9p2 移植到 KolibriOS，提供 `ssh` 客户端和 `sshd` 服务端（MENUET02 可执行文件），以及安装程序 `ssh-install` 和卸载程序 `ssh-uninstall`。

详细部署步骤见 [`docs/deploy-kolibrios-openssh.md`](docs/deploy-kolibrios-openssh.md)。

## 登录用户名和密码：users.ini

`sshd` 的密码登录账号保存在 guest 的一个 INI 文件里。**完整路径：**

```text
/hd1/1/users.ini
```

- `sshd` 先读 `/hd1/1/users.ini`，没有时再读 `/sys/settings/ssh/users.ini`。两个都没有时，没有任何账号，密码登录和公钥登录都会失败。
- 没有数据盘 `/hd1/1/` 时，安装程序会把文件装到 `/rd/1/`，但 `/rd/1/` 是内存盘，重启后会丢失，而且 `sshd` 不会读这个位置。正式使用请准备数据盘。

### 安装时初始化

安装服务端（选项 `2`）或客户端+服务端（选项 `3`）时，如果 `/hd1/1/users.ini` 还不存在，`ssh-install` 会询问：

```text
Initialize username and password now? (y/n)
```

回答 `y` 后，按提示输入用户名和密码，安装程序会写入 `/hd1/1/users.ini`。输入的字符会显示在屏幕上。如果 `/hd1/1/users.ini` 已经存在，安装程序不会覆盖它，会提示已保留。安装结束时，无论是否初始化、是否只装客户端，都会打印 `users.ini` 的完整路径。

用参数指定安装选项时（例如 `/hd1/1/ssh-install http://10.0.2.2:8088/ 2`）也会询问。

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

公钥登录使用 `/hd1/1/authorized_keys`，不依赖 `users.ini` 里的密码。
