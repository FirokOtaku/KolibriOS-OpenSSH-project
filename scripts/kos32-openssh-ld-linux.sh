#!/bin/bash
# Linux-native LD wrapper for OpenSSH (no cmd.exe / wslpath).
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
source "$SCRIPT_DIR/kos-env.sh"
PE_STUB="$SCRIPT_DIR/../tmp/261216_libressl-kos-build/extra/pei386_runtime_relocator.o"
args=("$@")
filtered=()
for a in "${args[@]}"; do
  case "$a" in
    -Wl,*) continue ;;
  esac
  filtered+=("$a")
done
# Bridge write/read/close onto sockets via kos_sock_io.c __wrap_*.
WRAP=(--wrap=write --wrap=read --wrap=close)
if [[ -f "$PE_STUB" ]]; then
  exec "$KOS32_BIN/kos32-ld" --disable-runtime-pseudo-reloc --disable-auto-import "${WRAP[@]}" "${filtered[@]}" "$PE_STUB"
else
  exec "$KOS32_BIN/kos32-ld" --disable-runtime-pseudo-reloc --disable-auto-import "${WRAP[@]}" "${filtered[@]}"
fi
