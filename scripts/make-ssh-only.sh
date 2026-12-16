#!/bin/bash
# Re-link patched Makefile and build ssh target (after configure).
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
WORKDIR="$REPO/tmp/261216_openssh-client-build/work"
LOGDIR="$REPO/tmp/261216_openssh-client-build/logs"
KOS_POSIX="$REPO/ports/kos-posix"
LDS="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/app-dynamic.lds"
SDKLIB="/mnt/c/environments/kos32-sdk/lib"
VENDOR_LIB="$REPO/third_party/kolibrios/contrib/sdk/lib"
BIN="/mnt/c/environments/kos32-gcc/msys/home/autobuild/tools/win32/bin"

export PATH="$BIN:$PATH"
export CC="$REPO/scripts/kos32-openssh-cc.sh"
export LD="$BIN/kos32-ld.exe"
export AR="$BIN/kos32-ar.exe"

KOS_POSIX_LIB="$KOS_POSIX/lib/libkos_posix.a"
PE_LD_APPEND="-S -T $LDS --image-base 0 -L $SDKLIB -L $VENDOR_LIB"
KOS_LINK_LIBS="$KOS_POSIX_LIB -lgcc -lc.dll -ldll"

mkdir -p "$LOGDIR"
bash "$REPO/scripts/build-kos-posix-lib.sh"

cd "$WORKDIR"
bash "$REPO/scripts/patch-openssh-kolibri.sh" "$WORKDIR"
if ! grep -qF "$PE_LD_APPEND" Makefile 2>/dev/null; then
  sed -i "s|^\(LDFLAGS=.*\)$|\1 $PE_LD_APPEND|" Makefile
  sed -i "s|^\(LDFLAGS_NOPIE=.*\)$|\1 $PE_LD_APPEND|" Makefile
fi
if ! grep -qF "$KOS_POSIX_LIB" Makefile 2>/dev/null; then
  sed -i "s|^LIBS=$|LIBS=$KOS_LINK_LIBS|" Makefile
fi

make ssh -j"$(nproc 2>/dev/null || echo 2)" 2>&1 | tee "$LOGDIR/make-ssh-live.log"