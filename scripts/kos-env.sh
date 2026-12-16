#!/bin/bash
# Sourceable env for KolibriOS kos32 toolchain on Linux (paths overridable).
# Usage: source scripts/kos-env.sh
#
# Override before sourcing:
#   KOS32_ROOT  KOS32_BIN  KOS32_SDKLIB  KOS32_RUNTIME_LIB

: "${KOS32_ROOT:=/workspace/environments}"
: "${KOS32_BIN:=${KOS32_ROOT}/kos32-gcc/win32/bin}"
: "${KOS32_SDKLIB:=${KOS32_ROOT}/kos32-sdk/lib}"
: "${KOS32_RUNTIME_LIB:=${KOS32_ROOT}/kos32-runtime/lib}"

export KOS32_ROOT KOS32_BIN KOS32_SDKLIB KOS32_RUNTIME_LIB
export PATH="$KOS32_BIN:$PATH"
if [[ -d "$KOS32_RUNTIME_LIB" ]]; then
  export LD_LIBRARY_PATH="$KOS32_RUNTIME_LIB${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
