#!/bin/bash
# Cross configure + partial build for OpenSSH 9.9p2 on KolibriOS (P1-3).
# Usage:
#   wsl bash scripts/build-openssh.sh              # --without-openssl smoke (default)
#   wsl bash scripts/build-openssh.sh --with-ssl   # LibreSSL stage if present
#
# Logs and objects under tmp/261216 openssh-client-build/

set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
OSS="$REPO/third_party/openssh-portable"
KOS_POSIX="$REPO/ports/kos-posix"
NEWINC="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include"
ZINC="$REPO/third_party/kolibrios/contrib/sdk/sources/zlib"
LDS="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/app-dynamic.lds"
VENDOR_LIB="$REPO/third_party/kolibrios/contrib/sdk/lib"
BIN="${KOS32_BIN:-/mnt/c/environments/kos32-gcc/msys/home/autobuild/tools/win32/bin}"
SDKLIB="${KOS32_SDKLIB:-/mnt/c/environments/kos32-sdk/lib}"

MODE="${1:---without-openssl}"

STAMP_DIR="$REPO/tmp/261216_openssh-client-build"
WORKDIR="$STAMP_DIR/work"
LOGDIR="$STAMP_DIR/logs"
FAILURES="$LOGDIR/failures.txt"
mkdir -p "$WORKDIR" "$LOGDIR"
: >"$FAILURES"

export PATH="$BIN:$PATH"
export CC="$REPO/scripts/kos32-openssh-cc.sh"
export LD="$BIN/kos32-ld.exe"
export AR="$BIN/kos32-ar.exe"
export RANLIB="$BIN/kos32-ranlib.exe"

export CPPFLAGS="-I$KOS_POSIX/include -I$NEWINC -I$ZINC"
export CFLAGS="-O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__"
# Keep configure link probes simple; full Kolibri LDFLAGS applied via Makefile edits + wrapper.
export LDFLAGS="-static"
export KOS_OPENSSH_LDFLAGS="-static -S -T $LDS --image-base 0 -L $SDKLIB -L $VENDOR_LIB"

# Kolibri PE link tests fail in autotools; cache common probes.
export ac_cv_func_malloc_0_nonnull=yes
export ac_cv_func_realloc_0_null=yes
export ac_cv_c_voidp=yes
export ac_cv_prog_cc_cross=yes
export ac_cv_prog_cc_g=no
export ac_cv_header_sys_select_h=yes
export ac_cv_header_sys_socket_h=yes
export ac_cv_header_netinet_in_h=yes
export ac_cv_header_arpa_inet_h=yes
export ac_cv_func_setresuid=no
export ac_cv_func_setresgid=no
export ac_cv_func_getpeereid=no
export ac_cv_func_getpeerucred=no
export ac_cv_func_dlopen=no
export ac_cv_func_secure_getenv=no
export ac_cv_func_explicit_bzero=no
export ac_cv_func_memset_s=no
export cross_compiling=yes

cat >"$WORKDIR/config.site" <<SITE
ac_cv_c_compiler_works=yes
ac_cv_prog_cc_works=yes
ac_cv_header_errno_h=yes
SITE

export CONFIG_SITE="$WORKDIR/config.site"

# Kolibri/newlib already provides these; avoid OpenSSH redefining them.
export ac_cv_struct_timespec=yes
export ac_cv_func_openpty=yes
export ac_cv_func_pselect=yes

CONFIGURE_ARGS=(
  --host=i686-pc-elf
  --prefix="$WORKDIR/install"
  --without-pam
  --without-selinux
  --without-shadow
  --without-ipaddr-display
  --without-rpath
  --disable-strip
  --disable-utmp
  --disable-utmpx
  --disable-wtmp
  --disable-wtmpx
  --disable-lastlog
  --disable-pututline
  --disable-pututxline
  --with-privsep-path=/sys/settings/ssh
  --with-privsep-user=root
  --with-sandbox=no
  --with-xauth=no
  --with-pid-dir=/tmp
)

if [[ "$MODE" == "--without-openssl" ]]; then
  CONFIGURE_ARGS+=(--without-openssl --without-zlib)
elif [[ "$MODE" == "--with-ssl" ]]; then
  SSL_PREFIX="$REPO/tmp/261216_libressl-kos-build/install"
  if [[ ! -d "$SSL_PREFIX/lib" ]]; then
    echo "LibreSSL install not found at $SSL_PREFIX/lib; run build-libressl-minimal or full libcrypto first." >&2
    exit 1
  fi
  export CPPFLAGS="$CPPFLAGS -I$SSL_PREFIX/include"
  export LDFLAGS="$LDFLAGS -L$SSL_PREFIX/lib"
  CONFIGURE_ARGS+=(--with-ssl-dir="$SSL_PREFIX")
else
  echo "Unknown mode: $MODE (use --without-openssl or --with-ssl)" >&2
  exit 1
fi

cd "$WORKDIR"
rm -f config.cache

echo "=== configure ($MODE) ===" | tee "$LOGDIR/configure-head.txt"
if ! bash "$OSS/configure" "${CONFIGURE_ARGS[@]}" 2>&1 | tee "$LOGDIR/configure.log"; then
  echo "configure failed; see $LOGDIR/configure.log" >&2
  exit 1
fi

bash "$REPO/scripts/patch-openssh-kolibri.sh" "$WORKDIR"

# Patch generated Makefile for Kolibri PE link + kos-posix static lib.
KOS_POSIX_LIB="$KOS_POSIX/lib/libkos_posix.a"
PE_LD_APPEND="-S -T $LDS --image-base 0 -L $SDKLIB -L $VENDOR_LIB"
KOS_LINK_LIBS="$KOS_POSIX_LIB -lgcc -lc.dll -ldll"

if [[ -f Makefile ]]; then
  echo "Building kos-posix static library..."
  bash "$REPO/scripts/build-kos-posix-lib.sh"

  if ! grep -qF "$PE_LD_APPEND" Makefile 2>/dev/null; then
    sed -i "s|^\(LDFLAGS=.*\)$|\1 $PE_LD_APPEND|" Makefile || true
    sed -i "s|^\(LDFLAGS_NOPIE=.*\)$|\1 $PE_LD_APPEND|" Makefile || true
  fi
  if ! grep -qF "$KOS_POSIX_LIB" Makefile 2>/dev/null; then
    sed -i "s|^LIBS=$|LIBS=$KOS_LINK_LIBS|" Makefile || true
  fi
  echo "Makefile link patch: LIBS=$KOS_LINK_LIBS" | tee "$LOGDIR/makefile-patch.txt"

fi

echo "=== make (continue on error, log symbols) ===" | tee "$LOGDIR/make-head.txt"
set +e
make ssh -j"$(nproc 2>/dev/null || echo 2)" 2>&1 | tee "$LOGDIR/make.log"
MAKE_RC=${PIPESTATUS[0]}
set -e

if [[ $MAKE_RC -ne 0 ]]; then
  echo "make exited $MAKE_RC" >>"$FAILURES"
  grep -E 'error:|undefined reference' "$LOGDIR/make.log" | tail -200 >"$LOGDIR/compile-errors.txt" || true
  set +e
  make ssh 2>&1 | tee "$LOGDIR/make-ssh.log"
  grep -E 'error:|undefined reference' "$LOGDIR/make-ssh.log" | tail -200 >>"$LOGDIR/compile-errors.txt" || true
  set -e
fi

echo "Done. Workdir=$WORKDIR logs=$LOGDIR"