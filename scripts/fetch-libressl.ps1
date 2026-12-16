# Fetch and extract LibreSSL 3.9.1 into third_party/libressl (official release tar).
$ErrorActionPreference = "Stop"

$Version = "3.9.1"
$TarName = "libressl-$Version.tar.gz"
$Urls = @(
    "https://ftp.openbsd.org/pub/OpenBSD/LibreSSL/$TarName"
    "https://mirror.isc.org/pub/OpenBSD/LibreSSL/$TarName"
)

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$TmpDir = Join-Path $RepoRoot "tmp\261216 libressl-fetch"
$Dest = Join-Path $RepoRoot "third_party\libressl"
$TarPath = Join-Path $TmpDir $TarName
$SevenZip = "C:\Program Files\7-Zip\7z.exe"

if (-not $env:HTTP_PROXY) { $env:HTTP_PROXY = "http://127.0.0.1:11080" }
if (-not $env:HTTPS_PROXY) { $env:HTTPS_PROXY = "http://127.0.0.1:11080" }

New-Item -ItemType Directory -Force -Path $TmpDir | Out-Null

if (-not (Test-Path $TarPath)) {
    $ok = $false
    foreach ($u in $Urls) {
        Write-Host "GET $u"
        curl.exe -L -f -o $TarPath $u
        if ($LASTEXITCODE -eq 0) { $ok = $true; break }
    }
    if (-not $ok) { throw "Failed to download $TarName (try proxy in AGENTS.md)" }
}

if (-not (Test-Path $SevenZip)) { throw "7-Zip not found at $SevenZip" }

# Preserve README.kos.md / .gitkeep
$readmeKos = Join-Path $Dest "README.kos.md"
$gitkeep = Join-Path $Dest ".gitkeep"
$readmeBytes = if (Test-Path $readmeKos) { [IO.File]::ReadAllBytes($readmeKos) } else { $null }

Get-ChildItem $Dest -Force | Where-Object { $_.Name -notin @(".gitkeep", "README.kos.md") } | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue

$Stage = Join-Path $TmpDir "extract-stage"
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force -Path $Stage | Out-Null

& $SevenZip x $TarPath "-o$Stage" -y | Out-Null
$inner = Join-Path $Stage "libressl-$Version"
if (-not (Test-Path $inner)) { throw "Unexpected tar layout (no libressl-$Version/)" }

Get-ChildItem $inner -Force | Move-Item -Destination $Dest -Force

if ($readmeBytes) { [IO.File]::WriteAllBytes($readmeKos, $readmeBytes) }
if (-not (Test-Path $gitkeep)) { New-Item -ItemType File -Path $gitkeep | Out-Null }

if (-not (Test-Path (Join-Path $Dest "configure"))) {
    throw "Extract failed: configure missing under $Dest"
}

Write-Host "OK: LibreSSL $Version -> $Dest" -ForegroundColor Green