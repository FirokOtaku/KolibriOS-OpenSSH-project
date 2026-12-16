#!/bin/bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
CMD_WIN="$(wslpath -w "$SCRIPT_DIR/kos32-openssh-cc.cmd")"
conv_args=()
for a in "$@"; do
  case "$a" in
    -I/mnt/*|-I/*) conv_args+=("-I$(wslpath -w "${a#-I}")") ;;
    /mnt/*) conv_args+=("$(wslpath -w "$a")") ;;
    *) conv_args+=("$a") ;;
  esac
done

quoted="${conv_args[*]}"

cmd.exe /c "call $CMD_WIN $quoted"
exit $?