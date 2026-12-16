#!/bin/bash
# Build static libkos_posix.a with Linux kos32-gcc.
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

KOS="$REPO/ports/kos-posix"
OUT="$KOS/lib"
OBJDIR="$REPO/tmp/261216_openssh-client-build/kos-posix-obj"
NEWINC="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include"
AR="$KOS32_BIN/kos32-ar"
CC="$KOS32_BIN/kos32-gcc"

mkdir -p "$OBJDIR" "$OUT"

sources=(
  "$KOS/src/kos_socket.c"
  "$KOS/src/kos_sock_io.c"
  "$KOS/src/kos_session.c"
  "$KOS/src/kos_nativeshell.c"
  "$KOS/src/kos_shellbridge.c"
  "$KOS/src/kos_pipe.c"
  "$KOS/src/kos_select.c"
  "$KOS/src/kos_fcntl.c"
  "$KOS/src/kos_entropy.c"
  "$KOS/src/kos_passwd.c"
  "$KOS/src/kos_process.c"
  "$KOS/src/kos_pty.c"
  "$KOS/src/kos_netdb.c"
  "$KOS/src/kos_inet.c"
  "$KOS/stubs/kos_resolv.c"
  "$KOS/src/kos_mman.c"
  "$KOS/src/kos_waitpid.c"
  "$KOS/src/kos_uio.c"
  "$KOS/src/kos_setsid.c"
  "$KOS/src/kos_syslog.c"
  "$KOS/src/kos_langinfo.c"
  "$KOS/src/kos_kill.c"
  "$KOS/src/kos_grp.c"
  "$KOS/src/kos_openssh_link_stubs.c"
  "$KOS/src/kos_dirent.c"
  "$KOS/src/kos_stdio_console.c"
)

objs=()
for src in "${sources[@]}"; do
  base="$(basename "$src" .c)"
  obj="$OBJDIR/$base.o"
  "$CC" -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ \
    -I"$KOS/include" -I"$NEWINC" -c -o "$obj" "$src"
  objs+=("$obj")
done

rm -f "$OUT/libkos_posix.a"
"$AR" rcs "$OUT/libkos_posix.a" "${objs[@]}"
echo "Wrote $OUT/libkos_posix.a"
ls -la "$OUT/libkos_posix.a"
