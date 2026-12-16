#!/bin/bash
# Post-configure patches for OpenSSH on KolibriOS (config.h + openbsd-compat/Makefile).
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
WORKDIR="${1:-$REPO/tmp/261216_openssh-client-build/work}"
KOS_POSIX="$REPO/ports/kos-posix"
OBC="$WORKDIR/openbsd-compat/Makefile"
CONFIG_H="$WORKDIR/config.h"

if [[ ! -f "$CONFIG_H" ]]; then
  echo "missing $CONFIG_H" >&2
  exit 1
fi

# config.status may emit CRLF on /mnt/i; normalize for sed anchors.
sed -i 's/\r$//' "$CONFIG_H"
# Kolibri newlib does not expose sa_family_t; let defines.h supply it.
sed -i 's|^#define HAVE_SA_FAMILY_T 1$|#undef HAVE_SA_FAMILY_T|' "$CONFIG_H"
# Prefer newlib fnmatch; avoid empty openbsd-compat/fnmatch.h when HAVE_FNMATCH_H=1.
sed -i 's|^/\* #undef HAVE_FNMATCH \*/$|#define HAVE_FNMATCH 1|' "$CONFIG_H"
sed -i 's|^#undef HAVE_FNMATCH$|#define HAVE_FNMATCH 1|' "$CONFIG_H"

kolibri_config_syms=(
  HAVE_ARC4RANDOM HAVE_ARC4RANDOM_BUF HAVE_ARC4RANDOM_STIR HAVE_ARC4RANDOM_UNIFORM
  HAVE_MBLEN HAVE_MBTOWC HAVE_REALPATH HAVE_WCWIDTH HAVE_NL_LANGINFO
  HAVE_STRUCT_TIMESPEC HAVE_OPENPTY HAVE_PSELECT HAVE_POLL HAVE_PPOLL
  HAVE_NETDB_H HAVE_STRUCT_ADDRINFO HAVE_GETADDRINFO HAVE_FREEADDRINFO
  HAVE_GETNAMEINFO HAVE_GAI_STRERROR HAVE_CONST_GAI_STRERROR_PROTO
  HAVE_SNPRINTF HAVE_STRUCT_TIMEVAL HAVE_UTIMES
  HAVE_TCGETPGRP HAVE_TCSENDBREAK HAVE_NANOSLEEP HAVE_USLEEP
  HAVE_TRUNCATE HAVE_UNSETENV HAVE_ISBLANK
  HAVE_GETLINE HAVE_GETENTROPY HAVE_RRESVPORT_AF HAVE_SETLINEBUF
  HAVE_WAITPID HAVE_MMAP HAVE_SYS_UN_H HAVE_SYS_UIO_H HAVE_WRITEV
  HAVE_SETSID HAVE_BINDRESVPORT HAVE_ENDGRENT HAVE_INET_NTOP HAVE_MKTEMP
  HAVE_LANGINFO_H HAVE_NL_LANGINFO HAVE_PATHS_H
  HAVE_SYS_STAT_H HAVE_SYS_TIME_H
)
for sym in "${kolibri_config_syms[@]}"; do
  # Autoconf may emit either `#undef SYM` or `/* #undef SYM */`.
  sed -i "s|^#undef ${sym}\$|#define ${sym} 1|" "$CONFIG_H"
  sed -i "s|^/\* #undef ${sym} \*/\$|#define ${sym} 1|" "$CONFIG_H"
done

size_syms=(
  'SIZEOF_SHORT_INT 2'
  'SIZEOF_INT 4'
  'SIZEOF_LONG_INT 4'
  'SIZEOF_LONG_LONG_INT 8'
  'SIZEOF_TIME_T 4'
  'SIZEOF_SIZE_T 4'
)
for pair in "${size_syms[@]}"; do
  sym="${pair%% *}"
  val="${pair#* }"
  sed -i "s|^#undef ${sym}\$|#define ${sym} ${val}|" "$CONFIG_H"
  sed -i "s|^/\* #undef ${sym} \*/\$|#define ${sym} ${val}|" "$CONFIG_H"
done

extra_have=(
  HAVE_INTXX_T HAVE_U_INTXX_T HAVE_UINTXX_T HAVE_U_INT64_T HAVE_U_INT
  HAVE_MODE_T HAVE_PID_T HAVE_SSIZE_T HAVE_SIZE_T
  HAVE_U_CHAR HAVE_CLOCK_T HAVE_SIG_ATOMIC_T
)
for sym in "${extra_have[@]}"; do
  sed -i "s|^#undef ${sym}\$|#define ${sym} 1|" "$CONFIG_H"
  sed -i "s|^/\* #undef ${sym} \*/\$|#define ${sym} 1|" "$CONFIG_H"
done
# Handle both `#undef X` and autoconf `/* #undef X */` forms.
if grep -qE '^(#undef SNPRINTF_CONST|/\* #undef SNPRINTF_CONST \*/)' "$CONFIG_H" 2>/dev/null; then
  sed -i 's|^#undef SNPRINTF_CONST|#define SNPRINTF_CONST const|' "$CONFIG_H"
  sed -i 's|^/\* #undef SNPRINTF_CONST \*/$|#define SNPRINTF_CONST const|' "$CONFIG_H"
fi
if grep -qE '^(#undef GETPGRP_VOID|/\* #undef GETPGRP_VOID \*/)' "$CONFIG_H" 2>/dev/null; then
  sed -i 's|^#undef GETPGRP_VOID$|#define GETPGRP_VOID 1|' "$CONFIG_H"
  sed -i 's|^/\* #undef GETPGRP_VOID \*/$|#define GETPGRP_VOID 1|' "$CONFIG_H"
fi
# newlib provides POSIX getpgrp(void).
sed -i 's|^/\* #undef HAVE_GETPGRP \*/$|#define HAVE_GETPGRP 1|' "$CONFIG_H"
sed -i 's|^#undef HAVE_GETPGRP$|#define HAVE_GETPGRP 1|' "$CONFIG_H"

if [[ -f "$OBC" ]]; then
  sed -i '/^\tarc4random\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tarc4random_uniform\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tfake-rfc2553\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tbsd-snprintf\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tbsd-getentropy\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tbsd-waitpid\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tbsd-poll\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tfnmatch\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tbindresvport\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tdaemon\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tgetcwd\.o/d' "$OBC" 2>/dev/null || true
  sed -i '/^\tinet_ntop\.o/d' "$OBC" 2>/dev/null || true
  sed -i 's/^OPENBSD=arc4random\.o \\$/OPENBSD=base64.o \\/' "$OBC" 2>/dev/null || true
  sed -i 's/^OPENBSD=$/OPENBSD=base64.o \\/' "$OBC" 2>/dev/null || true
  sed -i 's/^\t\$(RANLIB)/\ttrue # kos32: no ranlib # $(RANLIB)/' "$OBC" 2>/dev/null || true

  STUB_C="$KOS_POSIX/stubs/kos_getrrsetbyname.c"
  if ! grep -q 'kos_getrrsetbyname.c' "$OBC" 2>/dev/null; then
    cat >>"$OBC" <<RULE

getrrsetbyname.o: $STUB_C ../config.h
	\$(CC) \$(CFLAGS_NOPIE) \$(PICFLAG) \$(CPPFLAGS) -c $STUB_C -o getrrsetbyname.o
RULE
  fi
fi

echo "Patched Kolibri OpenSSH tree under $WORKDIR"