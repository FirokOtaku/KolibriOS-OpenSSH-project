#!/bin/bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
LD_WIN="$(wslpath -w "/mnt/c/environments/kos32-gcc/msys/home/autobuild/tools/win32/bin/kos32-ld.exe")"
conv_args=()
for a in "$@"; do
  case "$a" in
    -T/mnt/*|-T/*) conv_args+=("-T$(wslpath -w "${a#-T}")") ;;
    -L/mnt/*|-L/*) conv_args+=("-L$(wslpath -w "${a#-L}")") ;;
    /mnt/*) conv_args+=("$(wslpath -w "$a")") ;;
    *) conv_args+=("$a") ;;
  esac
done
cmd.exe /c "$LD_WIN ${conv_args[*]}"
exit $?