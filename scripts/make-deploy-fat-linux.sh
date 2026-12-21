#!/bin/bash
# P3-1：生成 KolibriOS OpenSSH 部署数据盘（FAT16 镜像），挂到 QEMU 后在 guest 中为 /hd1/1/。
#
# 用法：
#   bash scripts/make-deploy-fat-linux.sh [输出镜像]
# 默认输出：tmp/261217_p3_deploy/openssh-deploy.img
#
# 环境变量：
#   SSH_BIN / SSHD_BIN   MENUET02 格式的 ssh / sshd（默认取 P2-2 验证过的产物）
#   KEYDIR               host key 与客户端测试密钥目录（仓库外，默认 /workspace/sshd-kos-test/guest-keys）
#   HOST_SSH_PORT        宿主机 sshd 端口，写进客户端配置 Host smoke（默认 2226）
#   HOST_SSH_USER        宿主机 sshd 登录用户（默认 box）
#
# 镜像内含私钥（host key、客户端测试密钥），因此只能放在 tmp/ 或仓库外，不要提交。
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
OUTIMG="${1:-$REPO/tmp/261217_p3_deploy/openssh-deploy.img}"
STAGE="$REPO/tmp/261217_p3_deploy"
BIN="$STAGE/bin"
KEYDIR="${KEYDIR:-/workspace/sshd-kos-test/guest-keys}"
HOST_SSH_PORT="${HOST_SSH_PORT:-2226}"
HOST_SSH_USER="${HOST_SSH_USER:-box}"

SSH_BIN="${SSH_BIN:-$REPO/deploy/ssh}"
SSHD_BIN="${SSHD_BIN:-$REPO/deploy/sshd}"

for f in "$SSH_BIN" "$SSHD_BIN"; do
  [[ -f "$f" ]] || { echo "缺少二进制：$f" >&2; exit 1; }
  [[ "$(head -c 8 "$f")" == "MENUET02" ]] || { echo "不是 MENUET02：$f" >&2; exit 1; }
done

# 1. 组件：startsshd 与 conshim
if [[ ! -f "$BIN/startsshd" || ! -f "$BIN/conshim" ]]; then
  bash "$SCRIPT_DIR/build-kos-deploy-linux.sh"
fi

# 2. 密钥：host key（ed25519 + rsa）与 guest 客户端访问宿主机用的测试密钥
mkdir -p "$KEYDIR" && chmod 700 "$KEYDIR"
[[ -f "$KEYDIR/ssh_host_ed25519_key" ]] || ssh-keygen -q -t ed25519 -N '' -C kolibri-host -f "$KEYDIR/ssh_host_ed25519_key"
[[ -f "$KEYDIR/ssh_host_rsa_key" ]] || ssh-keygen -q -t rsa -b 3072 -N '' -C kolibri-host -f "$KEYDIR/ssh_host_rsa_key"
[[ -f "$KEYDIR/id_kos" ]] || ssh-keygen -q -t ed25519 -N '' -C kolibri-guest-client -f "$KEYDIR/id_kos"

# 3. 新建空 FAT 镜像（16 MiB，FAT16），不沿用旧烟测盘上的调试残留
mkdir -p "$(dirname "$OUTIMG")"
rm -f "$OUTIMG"
# 以既有、guest 已验证可读的 16 MiB FAT16 数据盘为模板，清空后写入部署文件
TEMPLATE="${FAT_TEMPLATE:-$REPO/tmp/261216_guest-ssh-smoke/ssh-fat.img}"
[[ -f "$TEMPLATE" ]] || { echo "缺少 FAT 模板：$TEMPLATE" >&2; exit 1; }
cp "$TEMPLATE" "$OUTIMG"
mdel -i "$OUTIMG" ::/* 2>/dev/null || true
mlabel -i "$OUTIMG" ::OPENSSH >/dev/null

put() { mcopy -o -i "$OUTIMG" "$1" "::$2"; }
put "$SSH_BIN" ssh
put "$SSHD_BIN" sshd
put "$BIN/startsshd" startsshd
put "$BIN/conshim" conshim
[[ -f "$BIN/ssh-install" ]] && put "$BIN/ssh-install" ssh-install
[[ -f "$BIN/ssh-uninstall" ]] && put "$BIN/ssh-uninstall" ssh-uninstall
put "$REPO/ports/kos-deploy/sshd_config" sshd_config
put "$REPO/ports/kos-posix/data/users.ini.example" users.ini.example
put "$REPO/ports/kos-deploy/network.ini" network.ini
sed -e "s/^    Port 2226$/    Port ${HOST_SSH_PORT}/" \
    -e "s/^    User box$/    User ${HOST_SSH_USER}/" \
    "$REPO/ports/kos-deploy/ssh_config" > "$STAGE/ssh_config.gen"
put "$STAGE/ssh_config.gen" ssh_config
put "$KEYDIR/ssh_host_ed25519_key" ssh_host_ed25519_key
put "$KEYDIR/ssh_host_rsa_key" ssh_host_rsa_key
put "$KEYDIR/id_kos" id_kos
[[ -f "$KEYDIR/users.ini" ]] && put "$KEYDIR/users.ini" users.ini
[[ -f "$KEYDIR/authorized_keys" ]] && put "$KEYDIR/authorized_keys" authorized_keys

echo "=== $OUTIMG ==="
mdir -i "$OUTIMG" ::
echo "host key 指纹："
ssh-keygen -lf "$KEYDIR/ssh_host_ed25519_key"
ssh-keygen -lf "$KEYDIR/ssh_host_rsa_key"
echo "guest 客户端公钥（需加入宿主机 sshd 的 authorized_keys）："
cat "$KEYDIR/id_kos.pub"
