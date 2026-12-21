#!/bin/bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

WORK="$REPO/tmp/261216_openssh-client-build/work"
SRC="$REPO/third_party/openssh-portable"
SSL="$REPO/tmp/261216_libressl-kos-build"
CC_WRAP="$REPO/scripts/kos32-openssh-cc-linux.sh"
LD_WRAP="$REPO/scripts/kos32-openssh-ld-linux.sh"
OBJCOPY="$KOS32_BIN/kos32-objcopy"
DEPLOY_HTTP="${DEPLOY_HTTP_ROOT:-/workspace/kolibrios-deploy}"

echo "=== kos-posix ==="
bash "$SCRIPT_DIR/build-kos-posix-lib-linux.sh"

cd "$WORK"

CFLAGS_COMMON=(
  -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__
  -pipe -Wextra -Wpointer-arith -Wuninitialized -Wsign-compare
  -Wsizeof-pointer-memaccess -Wno-pointer-sign -Wno-unused-parameter
  -Wno-unused-result -fno-strict-aliasing -D_FORTIFY_SOURCE=2 -ftrapv
  -fno-builtin-memset -DKOLIBRIOS_NOPRIVSEP
  -I. -I"$SRC"
  -I"$SSL/install/include"
  -I"$REPO/ports/kos-posix/include"
  -I"$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include"
  -I"$REPO/third_party/kolibrios/contrib/sdk/sources/zlib"
  -DSSHDIR=\"/sys/settings/ssh\"
  -D_PATH_SSH_PIDDIR=\"/tmp\"
  -D_PATH_PRIVSEP_CHROOT_DIR=\"/sys/settings/ssh\"
  -DHAVE_CONFIG_H
)

recompile() {
  local src="$1"
  local obj="$2"
  echo "CC $src -> $obj"
  "$CC_WRAP" "${CFLAGS_COMMON[@]}" -c "$src" -o "$obj"
}

# Prefer work-tree file if present, else VPATH source
compile_named() {
  local name="$1"
  if [[ -f "$WORK/$name.c" ]]; then
    recompile "$WORK/$name.c" "$WORK/$name.o"
  else
    recompile "$SRC/$name.c" "$WORK/$name.o"
  fi
}

if [[ ! -f kos_sys_auth_passwd.o ]]; then
  recompile "$REPO/ports/kos-sshd/kos_sys_auth_passwd.c" kos_sys_auth_passwd.o
fi

for n in sshd-session session auth2-pubkey auth2-pubkeyfile sftp-server sftp-common monitor_wrap serverloop; do
  compile_named "$n"
done

echo "=== link sshd-session ==="
"$LD_WRAP" -o sshd-session \
  sshd-session.o auth-rhosts.o auth-passwd.o kos_sys_auth_passwd.o audit.o audit-bsm.o audit-linux.o \
  platform.o sshpty.o sshlogin.o servconf.o serverloop.o auth.o auth2.o auth2-methods.o auth-options.o \
  session.o auth2-chall.o groupaccess.o auth-bsdauth.o auth2-hostbased.o auth2-kbdint.o auth2-none.o \
  auth2-passwd.o auth2-pubkey.o auth2-pubkeyfile.o monitor.o monitor_wrap.o auth-krb5.o auth2-gss.o \
  gss-serv.o gss-serv-krb5.o loginrec.o auth-pam.o auth-shadow.o auth-sia.o sftp-server.o sftp-common.o \
  sandbox-null.o sandbox-rlimit.o sandbox-systrace.o sandbox-darwin.o sandbox-seccomp-filter.o \
  sandbox-capsicum.o sandbox-pledge.o sandbox-solaris.o uidswap.o ssh-sk-client.o \
  -L"$SSL/install/lib" -L. -Lopenbsd-compat/ -static -S \
  -T "$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/app-dynamic.lds" \
  --image-base 0 \
  -L "$KOS32_SDKLIB" -L "$REPO/third_party/kolibrios/contrib/sdk/lib" \
  -lssh -lopenbsd-compat \
  "$SSL/install/lib/libcrypto.a" \
  "$SSL/extra/kos_lcrypto_aliases.o" \
  "$SSL/install/lib/libkos_pe_stub.a" \
  "$KOS32_SDKLIB/libz.dll.a" \
  "$REPO/ports/kos-posix/lib/libkos_posix.a" \
  -lgcc -lc.dll -ldll -lcrypto -lz

"$OBJCOPY" -O binary sshd-session "$REPO/deploy/sshd"
head -c 8 "$REPO/deploy/sshd"; echo
[[ "$(head -c 8 "$REPO/deploy/sshd")" == "MENUET02" ]] || { echo "ERROR: not MENUET02"; od -An -N16 -tx1 "$REPO/deploy/sshd"; exit 1; }
mkdir -p "$DEPLOY_HTTP"
cp -f "$REPO/deploy/sshd" "$DEPLOY_HTTP/sshd"
ls -la "$REPO/deploy/sshd" "$DEPLOY_HTTP/sshd"
echo "OK deploy/sshd ($(wc -c <"$REPO/deploy/sshd") bytes)"
