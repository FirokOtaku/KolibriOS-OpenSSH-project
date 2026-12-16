# Compile minimal LibreSSL crypto (ChaCha) + crypto_smoke for KolibriOS.
$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$LibSrc = Join-Path $RepoRoot "third_party\libressl"
if (-not (Test-Path (Join-Path $LibSrc "configure"))) {
    Write-Host "Run scripts/fetch-libressl.ps1 first." -ForegroundColor Yellow
    & (Join-Path $PSScriptRoot "fetch-libressl.ps1")
}

$DefaultBin = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin"
$Gcc = if ($env:KOS32_GCC) { $env:KOS32_GCC } else { Join-Path $DefaultBin "kos32-gcc.exe" }
$Ld = Join-Path (Split-Path $Gcc -Parent) "kos32-ld.exe"
$Objcopy = Join-Path (Split-Path $Gcc -Parent) "kos32-objcopy.exe"
$SdkLib = if ($env:KOS32_SDK_LIB) { $env:KOS32_SDK_LIB } else { "C:\environments\kos32-sdk\lib" }
$KolibriSdkSrc = Join-Path $RepoRoot "third_party\kolibrios\contrib\sdk"
$VendorSdkLib = Join-Path $KolibriSdkSrc "lib"
$Lds = Join-Path $KolibriSdkSrc "sources\newlib\app-dynamic.lds"
$NewlibInc = Join-Path $KolibriSdkSrc "sources\newlib\libc\include"
$LibresslInc = Join-Path $LibSrc "include"
$KosPosixInc = Join-Path $RepoRoot "ports\kos-posix\include"
$LkInc = Join-Path $RepoRoot "ports\libressl-kos\include"
$LkShim = Join-Path $LkInc "kos_libressl_shim.h"

$env:PATH = "$(Split-Path $Gcc -Parent);$env:PATH"
$OutDir = Join-Path $RepoRoot "tmp\261216 libressl-kos-build"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

function ToSlash([string]$p) { return $p.Replace("\", "/") }

$IncArgs = @(
    "-I$(ToSlash $KosPosixInc)"
    "-I$(ToSlash $NewlibInc)"
    "-I$(ToSlash $LibresslInc)"
    "-I$(ToSlash $LkInc)"
)
$Cflags = @(
    "-c", "-fno-ident", "-O2", "-fomit-frame-pointer",
    "-include", (ToSlash $LkShim),
    "-U__WIN32__", "-U_Win32", "-U_WIN32", "-U__MINGW32__", "-UWIN32"
) + $IncArgs

$Ldflags = @("-static", "-S", "-T", $Lds, "--image-base", "0")

$ChachaC = Join-Path $LibSrc "crypto\chacha\chacha.c"
$SmokeC = Join-Path $RepoRoot "ports\libressl-kos\examples\crypto_smoke.c"
$ChachaO = Join-Path $OutDir "chacha.o"
$SmokeO = Join-Path $OutDir "crypto_smoke.o"
$OutPe = Join-Path $OutDir "crypto_smoke"
$OutBin = Join-Path $OutDir "crypto_smoke.bin"

Write-Host "CC chacha.c"
& $Gcc @Cflags -o $ChachaO $ChachaC
if ($LASTEXITCODE -ne 0) { throw "chacha.c compile failed" }

Write-Host "CC crypto_smoke.c"
& $Gcc @Cflags -o $SmokeO $SmokeC
if ($LASTEXITCODE -ne 0) { throw "crypto_smoke.c compile failed" }

Write-Host "LD $OutPe"
& $Ld @Ldflags "-L$SdkLib" "-L$VendorSdkLib" "-o" $OutPe $SmokeO $ChachaO "-lgcc" "-lc.dll" "-ldll"
if ($LASTEXITCODE -ne 0) { throw "link failed" }

if (Test-Path $Objcopy) {
    & $Objcopy $OutPe -O binary $OutBin
}

Write-Host "OK: $OutPe" -ForegroundColor Green