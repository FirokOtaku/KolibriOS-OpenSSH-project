#!/bin/bash
# Linux entry: configure + build OpenSSH ssh for KolibriOS (P1-3 smoke).
# Default: --without-openssl
#   bash scripts/build-openssh-linux.sh
#   bash scripts/build-openssh-linux.sh --with-ssl
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

OSS="$REPO/third_party/openssh-portable"
KOS_POSIX="$REPO/ports/kos-posix"
NEWINC="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include"
ZINC="$REPO/third_party/kolibrios/contrib/sdk/sources/zlib"
LDS="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/app-dynamic.lds"
VENDOR_LIB="$REPO/third_party/kolibrios/contrib/sdk/lib"
SDKLIB="$KOS32_SDKLIB"
BIN="$KOS32_BIN"

MODE="${1:---without-openssl}"

STAMP_DIR="$REPO/tmp/261216_openssh-client-build"
WORKDIR="$STAMP_DIR/work"
LOGDIR="$STAMP_DIR/logs"
FAILURES="$LOGDIR/failures.txt"
mkdir -p "$WORKDIR" "$LOGDIR"
: >"$FAILURES"

export PATH="$BIN:$PATH"
export CC="$REPO/scripts/kos32-openssh-cc-linux.sh"
export LD="$REPO/scripts/kos32-openssh-ld-linux.sh"
export AR="$BIN/kos32-ar"
export RANLIB=true

export CPPFLAGS="-I$KOS_POSIX/include -I$NEWINC -I$ZINC"
export CFLAGS="-O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__"
export LDFLAGS="-static"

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
export ac_cv_struct_timespec=yes
export ac_cv_func_openpty=yes
export ac_cv_func_pselect=yes

cat >"$WORKDIR/config.site" <<SITE
ac_cv_c_compiler_works=yes
ac_cv_prog_cc_works=yes
ac_cv_header_errno_h=yes
SITE
export CONFIG_SITE="$WORKDIR/config.site"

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
  if [[ ! -f "$SSL_PREFIX/lib/libcrypto.a" ]]; then
    echo "LibreSSL install not found at $SSL_PREFIX/lib/libcrypto.a" >&2
    exit 1
  fi
  export CPPFLAGS="$CPPFLAGS -I$SSL_PREFIX/include"
  export LDFLAGS="$LDFLAGS -L$SSL_PREFIX/lib -L$SDKLIB -L$VENDOR_LIB"
  # Static libz.a exists in SDK; configure probes -lz / -lcrypto via CC wrapper.
  export LIBS="$SSL_PREFIX/lib/libcrypto.a $SSL_PREFIX/lib/libkos_pe_stub.a -lz"
  CONFIGURE_ARGS+=(--with-ssl-dir="$SSL_PREFIX" --with-zlib)
else
  echo "Unknown mode: $MODE" >&2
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

KOS_POSIX_LIB="$KOS_POSIX/lib/libkos_posix.a"
PE_LD_APPEND="-S -T $LDS --image-base 0 -L $SDKLIB -L $VENDOR_LIB"
KOLIBRI_LDFLAGS="-L. -Lopenbsd-compat/ -static $PE_LD_APPEND"
KOS_LINK_LIBS="$KOS_POSIX_LIB -lgcc -lc.dll -ldll"
if [[ "$MODE" == "--with-ssl" ]]; then
  # Static LibreSSL + SDK zlib import lib. Keep libcrypto before libc.
  WITH_SSL_LIBS="$SSL_PREFIX/lib/libcrypto.a $REPO/tmp/261216_libressl-kos-build/extra/kos_lcrypto_aliases.o $SSL_PREFIX/lib/libkos_pe_stub.a"
  if [[ -f "$SDKLIB/libz.dll.a" ]]; then
    WITH_SSL_LIBS="$WITH_SSL_LIBS $SDKLIB/libz.dll.a"
  elif [[ -f "$VENDOR_LIB/libz.dll.a" ]]; then
    WITH_SSL_LIBS="$WITH_SSL_LIBS $VENDOR_LIB/libz.dll.a"
  fi
  KOS_LINK_LIBS="$WITH_SSL_LIBS $KOS_LINK_LIBS"
  KOLIBRI_LDFLAGS="-L$SSL_PREFIX/lib $KOLIBRI_LDFLAGS"
fi

echo "Building kos-posix static library..."
bash "$REPO/scripts/build-kos-posix-lib-linux.sh"

if [[ -f Makefile ]]; then
  sed -i "s|^LD=.*|LD=bash $REPO/scripts/kos32-openssh-ld-linux.sh|" Makefile
  sed -i "s|^CC=.*|CC=$REPO/scripts/kos32-openssh-cc-linux.sh|" Makefile || true
  sed -i "s|^LDFLAGS=.*|LDFLAGS=$KOLIBRI_LDFLAGS|" Makefile
  sed -i "s|^LDFLAGS_NOPIE=.*|LDFLAGS_NOPIE=$KOLIBRI_LDFLAGS|" Makefile
  sed -i "s|^LIBS=.*|LIBS=$KOS_LINK_LIBS|" Makefile
  sed -i 's/^\t\$(RANLIB)/\ttrue # kos32: no ranlib # \$(RANLIB)/' Makefile 2>/dev/null || true
  echo "Makefile link patch applied" | tee "$LOGDIR/makefile-patch.txt"
fi

echo "=== make ssh ===" | tee "$LOGDIR/make-head.txt"
set +e
make ssh -j"$(nproc 2>/dev/null || echo 2)" 2>&1 | tee "$LOGDIR/make-ssh-linux.log"
MAKE_RC=${PIPESTATUS[0]}
set -e

if [[ $MAKE_RC -ne 0 ]]; then
  echo "make exited $MAKE_RC" | tee -a "$FAILURES"
  grep -E "error:|undefined reference" "$LOGDIR/make-ssh-linux.log" | tail -200 >"$LOGDIR/compile-errors-linux.txt" || true
  exit "$MAKE_RC"
fi

if [[ -f "$WORKDIR/ssh" ]]; then
  file "$WORKDIR/ssh" | tee "$LOGDIR/ssh-file-linux.txt"
  ls -la "$WORKDIR/ssh" | tee "$LOGDIR/ssh-size-linux.txt"
  mkdir -p "$REPO/deploy"

  # kos32-ld 在 app-dynamic.lds 未启用 OUTPUT_FORMAT("binary") 时输出 PE 外壳；
  # KolibriOS 加载器只认扁平 MENUET02。链接后统一 objcopy 成可执行格式。
  OBJCOPY="${OBJCOPY:-$BIN/kos32-objcopy}"
  if [[ ! -x "$OBJCOPY" ]]; then
    OBJCOPY="$BIN/kos32-objcopy.exe"
  fi
  HEAD_HEX="$(od -An -N8 -tx1 "$WORKDIR/ssh" | tr -d ' \n')"
  if [[ "$HEAD_HEX" == 4d5a* ]]; then
    echo "PE wrapper detected; flattening with $OBJCOPY -O binary" | tee -a "$LOGDIR/ssh-file-linux.txt"
    cp -f "$WORKDIR/ssh" "$WORKDIR/ssh.pe-wrapped"
    cp -f "$WORKDIR/ssh" "$REPO/deploy/ssh.pe-wrapped"
    "$OBJCOPY" -O binary "$WORKDIR/ssh.pe-wrapped" "$WORKDIR/ssh.menuet"
    cp -f "$WORKDIR/ssh.menuet" "$WORKDIR/ssh"
  elif [[ "$(od -An -N8 -tc "$WORKDIR/ssh" | tr -d ' \n')" == *MENUET02* ]] ||        [[ "$(head -c 8 "$WORKDIR/ssh")" == "MENUET02" ]]; then
    echo "Already MENUET02 flat binary" | tee -a "$LOGDIR/ssh-file-linux.txt"
    cp -f "$WORKDIR/ssh" "$WORKDIR/ssh.menuet"
  else
    echo "WARN: unknown ssh header; deploying as-is" | tee -a "$LOGDIR/ssh-file-linux.txt"
    cp -f "$WORKDIR/ssh" "$WORKDIR/ssh.menuet" || true
  fi

  # 校验扁平头
  if [[ "$(head -c 8 "$WORKDIR/ssh")" != "MENUET02" ]]; then
    echo "ERROR: deploy/ssh would not start with MENUET02" >&2
    od -An -N16 -tx1 "$WORKDIR/ssh" >&2 || true
    exit 1
  fi

  cp -f "$WORKDIR/ssh" "$REPO/deploy/ssh"
  cp -f "$WORKDIR/ssh.menuet" "$REPO/deploy/ssh.menuet"
  ls -la "$REPO/deploy/ssh" "$REPO/deploy/ssh.menuet" | tee -a "$LOGDIR/ssh-size-linux.txt"
  echo "OK: MENUET02 deploy/ssh ($(wc -c <"$REPO/deploy/ssh") bytes)"
else
  echo "ssh binary missing after make" >&2
  exit 1
fi
