#!/bin/bash
# 构建部署组件（Linux kos32 工具链）：
#   startsshd, conshim, ssh-install, ssh-uninstall
# 产物写到 tmp/261217_p3_deploy/bin/，并同步到 /workspace/kolibrios-deploy/。
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

OUT="$REPO/tmp/261217_p3_deploy/bin"
mkdir -p "$OUT"
SDKSRC="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib"
LDS="$SDKSRC/app-dynamic.lds"
KOS_POSIX="$REPO/ports/kos-posix"
DEPLOY_HTTP="${DEPLOY_HTTP_ROOT:-/workspace/kolibrios-deploy}"

echo "=== rebuild kos-posix (passwd / session SFTP hooks) ==="
bash "$SCRIPT_DIR/build-kos-posix-lib-linux.sh"

echo "=== startsshd ==="
kos32-gcc -c -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ \
  -I"$SDKSRC/libc/include" \
  -o "$OUT/startsshd.o" "$REPO/ports/kos-deploy/startsshd.c"
kos32-ld -o "$OUT/startsshd.pe" "$OUT/startsshd.o" -static -S \
  -T "$LDS" --image-base 0 \
  -L "$KOS32_SDKLIB" -L "$REPO/third_party/kolibrios/contrib/sdk/lib" \
  -lgcc -lc.dll
kos32-objcopy -O binary "$OUT/startsshd.pe" "$OUT/startsshd"
head -c 8 "$OUT/startsshd"; echo

echo "=== ssh-uninstall (ksys only) ==="
kos32-gcc -c -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ \
  -I"$SDKSRC/libc/include" \
  -o "$OUT/ssh-uninstall.o" "$REPO/ports/kos-deploy/ssh-uninstall.c"
kos32-ld -o "$OUT/ssh-uninstall.pe" "$OUT/ssh-uninstall.o" -static -S \
  -T "$LDS" --image-base 0 \
  -L "$KOS32_SDKLIB" -L "$REPO/third_party/kolibrios/contrib/sdk/lib" \
  -lgcc -lc.dll
kos32-objcopy -O binary "$OUT/ssh-uninstall.pe" "$OUT/ssh-uninstall"
head -c 8 "$OUT/ssh-uninstall"; echo

echo "=== ssh-install (needs kos-posix sockets) ==="
kos32-gcc -c -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ \
  -I"$KOS_POSIX/include" -I"$SDKSRC/libc/include" \
  -o "$OUT/ssh-install.o" "$REPO/ports/kos-deploy/ssh-install.c"
# wrap read/write/close for socket fds
kos32-ld --disable-runtime-pseudo-reloc --disable-auto-import \
  --wrap=write --wrap=read --wrap=close \
  -o "$OUT/ssh-install.pe" "$OUT/ssh-install.o" -static -S \
  -T "$LDS" --image-base 0 \
  -L "$KOS_POSIX/lib" -L "$KOS32_SDKLIB" -L "$REPO/third_party/kolibrios/contrib/sdk/lib" \
  -lkos_posix -lgcc -lc.dll -ldll
kos32-objcopy -O binary "$OUT/ssh-install.pe" "$OUT/ssh-install"
head -c 8 "$OUT/ssh-install"; echo

echo "=== conshim ==="
SHIM="$REPO/ports/kos-console-shim"
WORK="$OUT/shim"
mkdir -p "$WORK"
cp "$SHIM/console_shim.asm" "$WORK/console_shim.asm"
EXP="$(find "$REPO/third_party/kolibrios" -name export.inc 2>/dev/null | head -1 || true)"
if [[ -z "$EXP" ]]; then
  EXP="$REPO/tmp/261217_p22_resume/shimbuild/export.inc"
fi
cp "$EXP" "$WORK/export.inc"
sed 's/^format PE DLL at 0$/format PE DLL at 0/' "$WORK/console_shim.asm" > "$WORK/p0.asm"
sed 's/^format PE DLL at 0$/format PE DLL at 0x10000/' "$WORK/console_shim.asm" > "$WORK/p1.asm"
( cd "$WORK" && fasm p0.asm p0.pe >/dev/null && fasm p1.asm p1.pe >/dev/null )
python3 "$SHIM/pe2kdll.py" "$WORK/p0.pe" "$WORK/p1.pe" "$OUT/conshim"
ls -la "$OUT/startsshd" "$OUT/conshim" "$OUT/ssh-install" "$OUT/ssh-uninstall"

echo "=== sync to HTTP deploy root $DEPLOY_HTTP ==="
mkdir -p "$DEPLOY_HTTP"
for f in startsshd conshim ssh-install ssh-uninstall; do
  cp -f "$OUT/$f" "$DEPLOY_HTTP/$f"
done
cp -f "$REPO/ports/kos-deploy/sshd_config" "$DEPLOY_HTTP/sshd_config"
cp -f "$REPO/ports/kos-deploy/ssh_config" "$DEPLOY_HTTP/ssh_config"
cp -f "$REPO/ports/kos-posix/data/users.ini.example" "$DEPLOY_HTTP/users.ini.example"
# ssh/sshd binaries if present
[[ -f "$REPO/deploy/ssh" ]] && cp -f "$REPO/deploy/ssh" "$DEPLOY_HTTP/ssh"
[[ -f "$REPO/deploy/sshd" ]] && cp -f "$REPO/deploy/sshd" "$DEPLOY_HTTP/sshd"
ls -la "$DEPLOY_HTTP"
