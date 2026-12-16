#!/bin/bash
REPO=/mnt/i/projects/kolibri-os-openssh-project
SRC=$REPO/third_party/libressl
B=$REPO/tmp/261216_libressl-kos-build/work
BIN=/mnt/c/environments/kos32-gcc/msys/home/autobuild/tools/win32/bin
rm -rf "$B"
mkdir -p "$B"
cd "$B"
export PATH="$BIN:$PATH"
export CC="$BIN/kos32-gcc.exe"
export AR="$BIN/kos32-ar.exe"
export RANLIB="$BIN/kos32-ranlib.exe"
export CFLAGS="-O2 -fno-ident -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__"
NEWINC=$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/libc/include
export CPPFLAGS="-I$NEWINC"
cat > kos-cache.txt <<CACHE
ac_cv_c_compiler_works=yes
ac_cv_prog_cc_cross=yes
CACHE
"$SRC/configure" --host=i686-pc-elf --prefix="$B/install" --disable-shared --enable-static --cache-file=kos-cache.txt > configure.log 2>&1
rc=$?
tail -50 configure.log
echo CONFIGURE_exit=$rc
exit $rc
