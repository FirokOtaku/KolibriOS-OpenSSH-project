#!/bin/bash
# Build static libkos_posix.a for linking OpenSSH (Windows kos32-gcc via .cmd).
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
KOS="$REPO/ports/kos-posix"
OUT="$KOS/lib"
OBJDIR="$REPO/tmp/261216_openssh-client-build/kos-posix-obj"
CMD_WIN="$(wslpath -w "$REPO/scripts/kos32-openssh-cc.cmd")"
NEWINC_WIN="$(wslpath -w "$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include")"
KOSINC_WIN="$(wslpath -w "$KOS/include")"
AR_WIN="$(wslpath -w "/mnt/c/environments/kos32-gcc/msys/home/autobuild/tools/win32/bin/kos32-ar.exe")"
# kos32 toolchain ships ar but not ranlib; index is optional for our static lib.

mkdir -p "$OBJDIR" "$OUT"

sources=(
  "$KOS/src/kos_socket.c"
  "$KOS/src/kos_sock_io.c"
  "$KOS/src/kos_session.c"
  "$KOS/src/kos_nativeshell.c"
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

objs_win=()
for src in "${sources[@]}"; do
  base="$(basename "$src" .c)"
  obj="$OBJDIR/$base.o"
  obj_win="$(wslpath -w "$obj")"
  src_win="$(wslpath -w "$src")"
  cmd.exe /c "call $CMD_WIN -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ -I$KOSINC_WIN -I$NEWINC_WIN -c -o $obj_win $src_win"
  objs_win+=("$obj_win")
done

lib_win="$(wslpath -w "$OUT/libkos_posix.a")"
rm -f "$OUT/libkos_posix.a"
obj_list="${objs_win[*]}"
cmd.exe /c "$AR_WIN rcs $lib_win $obj_list"
echo "Wrote $OUT/libkos_posix.a"