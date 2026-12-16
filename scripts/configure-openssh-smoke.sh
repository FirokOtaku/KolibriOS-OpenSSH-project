#!/bin/bash
# OpenSSH 9.9p2 cross configure draft: --without-openssl smoke ONLY (not for release).
# Run in WSL after kos-posix + zlib paths are wired; does not require LibreSSL.
#
# Usage:
#   wsl bash scripts/configure-openssh-smoke.sh
#
# Expected outcome: generate Makefile with OPENSSL_DISABLED / WITHOUT_OPENSSL internal paths.
# Full compile is P1-3; this script focuses on configure flags documentation + dry-run.

set -u
REPO=/mnt/i/projects/kolibri-os-openssh-project
OSS=$REPO/third_party/openssh-portable
KOS_POSIX=$REPO/ports/kos-posix
NEWINC=$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include
ZINC=$REPO/third_party/kolibrios/contrib/sdk/sources/zlib
B=$REPO/tmp/261216_openssh-smoke-config/work
# P1-3 main build uses tmp/261216_openssh-client-build (underscore, no spaces — kos32 on cmd.exe).
BIN=/mnt/c/environments/kos32-gcc/msys/home/autobuild/tools/win32/bin
SDKLIB=/mnt/c/environments/kos32-sdk/lib

rm -rf "$B"
mkdir -p "$B"
cd "$B"

export PATH="$BIN:$PATH"
export CC="$BIN/kos32-gcc.exe"
export AR="$BIN/kos32-ar.exe"
export RANLIB="$BIN/kos32-ranlib.exe"
export CPPFLAGS="-I$KOS_POSIX/include -I$NEWINC -I$ZINC"
export CFLAGS="-O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__"
# Kolibri PE link flags (configure may still fail link tests; cache as needed)
export LDFLAGS="-static"

"$OSS/configure" \
  --host=i686-pc-elf \
  --prefix="$B/install" \
  --without-openssl \
  --without-zlib \
  --without-pam \
  --without-selinux \
  --without-shadow \
  --without-ipaddr-display \
  --without-rpath \
  --disable-strip \
  --disable-utmp \
  --disable-utmpx \
  --disable-wtmp \
  --disable-wtmpx \
  --disable-lastlog \
  --disable-session-stats \
  --disable-pututline \
  --disable-pututxline \
  --disable-utimes \
  --with-privsep-path=/sys/settings/ssh \
  --with-privsep-user=root \
  --with-sandbox=no \
  --with-xauth=no \
  --with-pid-dir=/tmp \
  2>&1 | tee "$B/configure.log"

echo "See docs/deps-crypto-zlib.md: without-openssl cannot interoperate with RSA/DH-GEX peers."