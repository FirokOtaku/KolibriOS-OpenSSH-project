#!/bin/bash
# Cross-build LibreSSL libcrypto.a for KolibriOS (kos32).
# Output: tmp/261216_libressl-kos-build/install/{lib/libcrypto.a,include/}
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

SRC="$REPO/third_party/libressl"
B="$REPO/tmp/261216_libressl-kos-build"
WORKDIR="$B/work"
SHIM="$REPO/ports/libressl-kos/include"
KOSPOSIX="$REPO/ports/kos-posix/include"
NEWINC="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include"
CCWRAP="$REPO/scripts/kos32-openssh-cc-linux.sh"
LDWRAP="$REPO/scripts/kos32-openssh-ld-linux.sh"

mkdir -p "$B/logs" "$B/install"
export PATH="$KOS32_BIN:$PATH"
export CC="$CCWRAP"
export AR=kos32-ar
export RANLIB=true
export STRIP=true
export LD="$LDWRAP"
export CFLAGS="-O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ -include $SHIM/kos_libressl_shim.h"
export CPPFLAGS="-I$SHIM -I$KOSPOSIX -I$NEWINC"
export LDFLAGS="-static"
export LIBS=""

NEW_CPPFLAGS="-I$SHIM -I$KOSPOSIX -I$NEWINC"

if [[ ! -f "$WORKDIR/crypto/Makefile" ]]; then
  rm -rf "$WORKDIR"
  mkdir -p "$WORKDIR"
  cd "$WORKDIR"
  cat > kos-cache.txt <<'CACHE'
ac_cv_c_compiler_works=yes
ac_cv_prog_cc_cross=yes
ac_cv_prog_cc_c_o=yes
lt_cv_prog_compiler_c_o=yes
ac_cv_header_pthread_h=no
ac_cv_header_dlfcn_h=no
ac_cv_func_arc4random_buf=no
ac_cv_func_arc4random_uniform=no
ac_cv_func_explicit_bzero=no
ac_cv_func_getentropy=no
ac_cv_func_getprogname=no
ac_cv_func_syslog_r=no
ac_cv_func_timingsafe_bcmp=no
ac_cv_func_timingsafe_memcmp=no
ac_cv_func_strlcat=no
ac_cv_func_strlcpy=no
ac_cv_func_strtonum=no
ac_cv_func_reallocarray=no
ac_cv_func_recallocarray=no
ac_cv_func_freezero=no
ac_cv_func_getauxval=no
ac_cv_func_pledge=no
ac_cv_func_dladdr=no
ac_cv_func_pipe2=no
ac_cv_func_accept4=no
ac_cv_func_b64_ntop=no
ac_cv_func_madvise=no
ac_cv_func_clock_gettime=yes
ac_cv_c_bigendian=no
ac_cv_sizeof_long=4
ac_cv_sizeof_long_long=8
ac_cv_sizeof_int=4
ac_cv_sizeof_short=2
ac_cv_sizeof_void_p=4
ac_cv_sizeof_time_t=4
ac_cv_sizeof_off_t=4
ax_cv_check_cflags___fcf_protection_full=no
ax_cv_check_cflags___fstack_protector_strong=no
CACHE
  "$SRC/configure" \
    --host=i686-pc-elf \
    --build=x86_64-pc-linux-gnu \
    --prefix="$B/install" \
    --disable-shared \
    --enable-static \
    --disable-tests \
    --disable-asm \
    --with-openssldir=/sys/settings/ssl \
    --cache-file=kos-cache.txt \
    > "$B/logs/configure.log" 2>&1
  find "$WORKDIR" -name Makefile -print0 | xargs -0 sed -i \
    -e 's/ -fcf-protection=full//g' \
    -e 's/ -fstack-protector-strong//g' \
    -e 's/ -D_FORTIFY_SOURCE=2//g'
fi

cd "$WORKDIR"
echo "=== make libcrypto $(date '+%F %T') ==="
make -C crypto libcrypto.la -j"$(nproc)" CPPFLAGS="$NEW_CPPFLAGS" 2>&1 | tee "$B/logs/make-libcrypto.log"

# Install static lib + headers
mkdir -p "$B/install/lib" "$B/install/include"
if [[ -f crypto/.libs/libcrypto.a ]]; then
  cp -f crypto/.libs/libcrypto.a "$B/install/lib/"
elif [[ -f crypto/libcrypto.a ]]; then
  cp -f crypto/libcrypto.a "$B/install/lib/"
else
  # libtool may leave .o list; try ar from .libs
  echo "libcrypto.a missing; attempting extract from libcrypto.la" >&2
  exit 1
fi

# Headers: upstream include/openssl + generated
rm -rf "$B/install/include/openssl"
mkdir -p "$B/install/include"
cp -a "$SRC/include/openssl" "$B/install/include/"
if [[ -d "$WORKDIR/include/openssl" ]]; then
  cp -a "$WORKDIR/include/openssl/." "$B/install/include/openssl/" 2>/dev/null || true
fi
# Also install our endian/pthread? OpenSSH uses openssl/*.h mainly.

# Compile and archive syslog stub into libcrypto if needed (symbols)
if ! kos32-nm "$B/install/lib/libcrypto.a" 2>/dev/null | grep -q ' syslog_r$'; then
  "$CCWRAP" -c -O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ \
    -I"$SHIM" -I"$NEWINC" \
    -o "$B/kos_syslog.o" "$REPO/ports/libressl-kos/src/kos_syslog.c"
  kos32-ar r "$B/install/lib/libcrypto.a" "$B/kos_syslog.o"
fi

echo "OK: $B/install/lib/libcrypto.a"
ls -la "$B/install/lib/libcrypto.a"
