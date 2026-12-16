#!/bin/bash
# Linux-native CC wrapper for OpenSSH/LibreSSL configure/make (no cmd.exe / wslpath).
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
source "$SCRIPT_DIR/kos-env.sh"

GCC="$KOS32_BIN/kos32-gcc"
LD="$KOS32_BIN/kos32-ld"
REPO="$(cd "$SCRIPT_DIR/.." && pwd)"
LDS="$REPO/third_party/kolibrios/contrib/sdk/sources/newlib/app-dynamic.lds"
VENDOR_LIB="$REPO/third_party/kolibrios/contrib/sdk/lib"
PE_STUB="$REPO/tmp/261216_libressl-kos-build/extra/pei386_runtime_relocator.o"

case "${1:-}" in
  --version|-v|-V|-qversion|-version)
    exec "$GCC" --version
    ;;
esac

args=("$@")
is_compile=0
has_conftest=0
for a in "${args[@]}"; do
  [[ "$a" == "-c" ]] && is_compile=1
  [[ "$a" == *conftest* ]] && has_conftest=1
done

if [[ $is_compile -eq 1 ]]; then
  exec "$GCC" "$@"
fi

if [[ $has_conftest -eq 1 && -f conftest.c ]]; then
  filtered=()
  link_libs=()
  link_lpaths=()
  prev=""
  for a in "${args[@]}"; do
    if [[ -n "$prev" ]]; then
      case "$prev" in
        -o) prev=""; continue ;;
        -L) link_lpaths+=("-L$a"); prev=""; continue ;;
        -l) link_libs+=("-l$a"); prev=""; continue ;;
      esac
    fi
    case "$a" in
      conftest.c|conftest) ;;
      -o|-L|-l) prev="$a" ;;
      -L*) link_lpaths+=("$a") ;;
      -l*) link_libs+=("$a") ;;
      *.a) link_libs+=("$a") ;;
      -Wl,*) ;; # drop host ELF hardening flags for kos32-ld
      *) filtered+=("$a") ;;
    esac
  done
  rm -f conftest-kos.o conftest-kos.exe conftest
  "$GCC" "${filtered[@]}" -c -o conftest-kos.o conftest.c
  stub_args=()
  if [[ -f "$PE_STUB" ]]; then stub_args+=("$PE_STUB"); fi
  "$LD" -static -S -T "$LDS" --image-base 0 --disable-runtime-pseudo-reloc --disable-auto-import \
    -L "$KOS32_SDKLIB" -L "$VENDOR_LIB" "${link_lpaths[@]}" \
    -o conftest-kos.exe conftest-kos.o "${stub_args[@]}" "${link_libs[@]}" -lgcc -lc.dll -ldll
  cp -f conftest-kos.exe conftest
  exit 0
fi

exec "$GCC" "$@"
