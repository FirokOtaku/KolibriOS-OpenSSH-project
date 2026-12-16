# Build zlib_smoke (+ optional crypto_smoke via build-libressl-minimal.ps1).
$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$KosPosix = Join-Path $RepoRoot "ports\kos-posix"
$KolibriSdkSrc = Join-Path $RepoRoot "third_party\kolibrios\contrib\sdk"
$NewlibInc = Join-Path $KolibriSdkSrc "sources\newlib\libc\include"
$Lds = Join-Path $KolibriSdkSrc "sources\newlib\app-dynamic.lds"

$DefaultBin = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin"
$Gcc = if ($env:KOS32_GCC) { $env:KOS32_GCC } else { Join-Path $DefaultBin "kos32-gcc.exe" }
$Ld = Join-Path (Split-Path $Gcc -Parent) "kos32-ld.exe"
$Objcopy = Join-Path (Split-Path $Gcc -Parent) "kos32-objcopy.exe"
$SdkLib = if ($env:KOS32_SDK_LIB) { $env:KOS32_SDK_LIB } else { "C:\environments\kos32-sdk\lib" }
$VendorSdkLib = Join-Path $KolibriSdkSrc "lib"

$env:PATH = "$(Split-Path $Gcc -Parent);$env:PATH"
$OutDir = Join-Path $RepoRoot "tmp\261216 deps-smoke-build"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$IncArgs = @(
    "-I$(Join-Path $KosPosix 'include')"
    "-I$NewlibInc"
    "-I$(Join-Path $KolibriSdkSrc 'sources\zlib')"
)
$Cflags = @(
    "-c", "-fno-ident", "-O2", "-fomit-frame-pointer",
    "-U__WIN32__", "-U_Win32", "-U_WIN32", "-U__MINGW32__", "-UWIN32"
) + $IncArgs
$Ldflags = @("-static", "-S", "-T", $Lds, "--image-base", "0")

$ZlibSmoke = Join-Path $KosPosix "examples\zlib_smoke.c"
$ZObj = Join-Path $OutDir "zlib_smoke.o"
$ZPe = Join-Path $OutDir "zlib_smoke"

Write-Host "CC zlib_smoke.c"
& $Gcc @Cflags -o $ZObj $ZlibSmoke
if ($LASTEXITCODE -ne 0) { throw "zlib_smoke compile failed" }

Write-Host "LD zlib_smoke ( -lz.dll )"
& $Ld @Ldflags "-L$SdkLib" "-L$VendorSdkLib" "-o" $ZPe $ZObj "-lgcc" "-lz.dll" "-lc.dll" "-ldll"
if ($LASTEXITCODE -ne 0) { throw "zlib_smoke link failed" }

if (Test-Path $Objcopy) {
    & $Objcopy $ZPe -O binary (Join-Path $OutDir "zlib_smoke.bin")
}

Write-Host "OK: $ZPe" -ForegroundColor Green
Write-Host "Optional: scripts/build-libressl-minimal.ps1 for crypto_smoke"