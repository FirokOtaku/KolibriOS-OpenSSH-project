# OpenSSH 9.9p2 cross build for KolibriOS (P1-3).
# Default: --without-openssl smoke (configure + partial make).
# Delivery path: LibreSSL libcrypto + SDK zlib (see docs/openssh-client-mvp.md).

param(
    [ValidateSet('--without-openssl', '--with-ssl')]
    [string]$Mode = '--without-openssl'
)

$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

# Normalize CRLF on helper scripts (WSL + upstream configure).
$shScripts = @(
    'scripts/build-openssh.sh',
    'scripts/kos32-openssh-cc.sh',
    'scripts/build-kos-posix-lib.sh',
    'scripts/configure-openssh-smoke.sh',
    'scripts/patch-openssh-kolibri.sh',
    'scripts/make-ssh-only.sh'
)
foreach ($rel in $shScripts) {
    $p = Join-Path $RepoRoot $rel
    if (Test-Path $p) {
        $bytes = [IO.File]::ReadAllBytes($p)
        $text = [Text.Encoding]::UTF8.GetString($bytes) -replace "`r`n", "`n" -replace "`r", ""
        [IO.File]::WriteAllText($p, $text, [Text.UTF8Encoding]::new($false))
    }
}

$configure = Join-Path $RepoRoot 'third_party\openssh-portable\configure'
if (Test-Path $configure) {
    $bytes = [IO.File]::ReadAllBytes($configure)
    $text = [Text.Encoding]::UTF8.GetString($bytes) -replace "`r`n", "`n" -replace "`r", ""
    [IO.File]::WriteAllText($configure, $text, [Text.UTF8Encoding]::new($false))
}

foreach ($aux in @('config.sub', 'config.guess', 'install-sh')) {
    $p = Join-Path $RepoRoot "third_party\openssh-portable\$aux"
    if (Test-Path $p) {
        $bytes = [IO.File]::ReadAllBytes($p)
        $text = [Text.Encoding]::UTF8.GetString($bytes) -replace "`r`n", "`n" -replace "`r", ""
        [IO.File]::WriteAllText($p, $text, [Text.UTF8Encoding]::new($false))
    }
}

if (-not (Get-Command wsl -ErrorAction SilentlyContinue)) {
    Write-Error 'WSL is required for OpenSSH configure/make (bash + make).'
}

Write-Host "Mode: $Mode" -ForegroundColor Cyan
Write-Host "Logs: tmp\261216_openssh-client-build\logs\" -ForegroundColor Cyan

$wslMode = $Mode
$shWsl = (wsl wslpath -a (Join-Path $RepoRoot 'scripts\build-openssh.sh')).Trim()
wsl bash $shWsl $wslMode
exit $LASTEXITCODE