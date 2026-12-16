#!/bin/bash
# P3-1：构建部署所需的 Kolibri 组件（Linux kos32 工具链）。
#   - startsshd：启动 sshd 的小启动器（ports/kos-deploy/startsshd.c）
#   - conshim  ：console.obj shim（ports/kos-console-shim），交互会话接 /sys/shell 用
# 产物写到 tmp/261217_p3_deploy/bin/。ssh / sshd 本体由既有构建脚本产出。
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

OUT="$REPO/tmp/261217_p3_deploy/bin"
mkdir -p "$OUT"
SDKSRC="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib"
LDS="$SDKSRC/app-dynamic.lds"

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

echo "=== conshim ==="
SHIM="$REPO/ports/kos-console-shim"
WORK="$OUT/shim"
mkdir -p "$WORK"
cp "$SHIM/console_shim.asm" "$WORK/console_shim.asm"
# export.inc 取自上游 kolibrios 源码树（若存在），否则用构建时保存的副本
EXP="$(find "$REPO/third_party/kolibrios" -name export.inc 2>/dev/null | head -1 || true)"
if [[ -z "$EXP" ]]; then
  EXP="$REPO/tmp/261217_p22_resume/shimbuild/export.inc"
fi
cp "$EXP" "$WORK/export.inc"
sed 's/^format PE DLL at 0$/format PE DLL at 0/' "$WORK/console_shim.asm" > "$WORK/p0.asm"
sed 's/^format PE DLL at 0$/format PE DLL at 0x10000/' "$WORK/console_shim.asm" > "$WORK/p1.asm"
( cd "$WORK" && fasm p0.asm p0.pe >/dev/null && fasm p1.asm p1.pe >/dev/null )
python3 "$SHIM/pe2kdll.py" "$WORK/p0.pe" "$WORK/p1.pe" "$OUT/conshim"
ls -la "$OUT/startsshd" "$OUT/conshim"
