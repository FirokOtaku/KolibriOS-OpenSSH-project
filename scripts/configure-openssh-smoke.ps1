# Documents OpenSSH 9.9p2 Kolibri cross-configure flags (--without-openssl smoke path).
# Full configure runs under WSL (see configure-openssh-smoke.sh). Delivery path uses LibreSSL.

$ErrorActionPreference = "Stop"

@"

=== OpenSSH 9.9p2 KolibriOS configure (P1-2 smoke draft) ===

DELIVERY (P1-3+): link LibreSSL libcrypto + SDK zlib; do NOT ship --without-openssl.

Smoke-only (verify OS shims, not crypto interop):
  --without-openssl          EXPERIMENTAL; no RSA host key / no DH-GEX
  --without-zlib             optional; skip zlib if guest zlib.dll missing in test
  --host=i686-pc-elf         placeholder; use kos32-gcc as CC (see .sh)
  CPPFLAGS: -I ports/kos-posix/include (FIRST) -I newlib -I zlib
  LDFLAGS:  Kolibri app link: -static -T app-dynamic.lds -lc.dll -ldll [-lz.dll] [-lcrypto]

Disable typical Linux-only:
  --without-pam --without-selinux --without-shadow
  --disable-utmp --disable-wtmp --disable-lastlog
  --with-sandbox=no --with-xauth=no
  privsep: still compiled; runtime弱化见 P2-1 补丁

Run configure (WSL):
  wsl bash scripts/configure-openssh-smoke.sh
  log: tmp/261216_openssh-smoke-config/work/configure.log

Interoperability (docs/deps-crypto-zlib.md):
  asm Kolibri ssh: RSA + DH-GEX + chacha -> needs LibreSSL for OpenSSH peer
  standard ssh/sshd: needs RSA/Ed25519 host keys + full libcrypto

"@ | Write-Host

$sh = Join-Path $PSScriptRoot "configure-openssh-smoke.sh"
if (Get-Command wsl -ErrorAction SilentlyContinue) {
    Write-Host "To run configure, execute: wsl bash $sh" -ForegroundColor Cyan
} else {
    Write-Host "WSL not found; read configure-openssh-smoke.sh manually." -ForegroundColor Yellow
}