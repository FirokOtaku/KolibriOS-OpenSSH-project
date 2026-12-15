# Build kos-posix hello + tcp_echo with kos32-gcc (Kolibri newlib / libc.dll style).
# Mirrors contrib/sdk/sources/hello_dll/hello_test/Makefile link flags.

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$KosPosix = Join-Path $RepoRoot "ports\kos-posix"
$KolibriSdkSrc = Join-Path $RepoRoot "third_party\kolibrios\contrib\sdk"
$NewlibInc = Join-Path $KolibriSdkSrc "sources\newlib\libc\include"
$Lds = Join-Path $KolibriSdkSrc "sources\newlib\app-dynamic.lds"

$DefaultBin = "C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin"
$DefaultGcc = Join-Path $DefaultBin "kos32-gcc.exe"
$DefaultSdkLib = "C:\environments\kos32-sdk\lib"
$VendorSdkLib = Join-Path $KolibriSdkSrc "lib"

$Gcc = if ($env:KOS32_GCC) { $env:KOS32_GCC } else { $DefaultGcc }
$Ld = if ($env:KOS32_LD) { $env:KOS32_LD } else { Join-Path (Split-Path $Gcc -Parent) "kos32-ld.exe" }
$Objcopy = Join-Path (Split-Path $Gcc -Parent) "kos32-objcopy.exe"
$SdkLib = if ($env:KOS32_SDK_LIB) { $env:KOS32_SDK_LIB } else { $DefaultSdkLib }

# Ensure compiler driver + cc1 can find 32-bit runtime DLLs next to kos32-gcc.
$env:PATH = "$(Split-Path $Gcc -Parent);$env:PATH"

$OutDir = Join-Path $RepoRoot "tmp\261215 tcp-echo-build"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

function Fail-Toolchain([string]$Message) {
    Write-Host "ERROR: $Message" -ForegroundColor Red
    Write-Host "KOS32_GCC=$Gcc"
    Write-Host "SDK lib=$SdkLib"
    Write-Host "Need 32-bit DLLs beside gcc: libiconv-2.dll libgmp-10.dll libmpfr-4.dll libmpc-3.dll"
    exit 1
}

foreach ($p in @($Gcc, $Ld, $Lds, $NewlibInc, $SdkLib)) {
    if (-not (Test-Path $p)) { Fail-Toolchain "missing: $p" }
}

$IncArgs = @(
    "-I$(Join-Path $KosPosix 'include')"
    "-I$NewlibInc"
)
$Cflags = @(
    "-c", "-fno-ident", "-O2", "-fomit-frame-pointer",
    "-U__WIN32__", "-U_Win32", "-U_WIN32", "-U__MINGW32__", "-UWIN32"
) + $IncArgs

# Official app pattern: -static -T app-dynamic.lds + import libc.dll
$Ldflags = @(
    "-static", "-S", "-T", $Lds, "--image-base", "0"
)

function Build-App([string]$Name, [string[]]$Sources) {
    $Objects = @()
    foreach ($src in $Sources) {
        $base = [System.IO.Path]::GetFileNameWithoutExtension($src)
        $obj = Join-Path $OutDir "$base.o"
        Write-Host "CC $src"
        & $Gcc @Cflags -o $obj $src
        if ($LASTEXITCODE -ne 0) {
            Fail-Toolchain "compile failed for $src (exit $LASTEXITCODE)"
        }
        $Objects += $obj
    }
    $OutPe = Join-Path $OutDir $Name
    $OutBin = Join-Path $OutDir "$Name.bin"
    Write-Host "LD $OutPe"
    # Installed SDK has libc.dll.a; vendor tree has matching libgcc.a
    & $Ld @Ldflags "-L$SdkLib" "-L$VendorSdkLib" "-o" $OutPe @Objects "-lgcc" "-lc.dll" "-ldll"
    if ($LASTEXITCODE -ne 0) {
        Fail-Toolchain "link failed for $Name (exit $LASTEXITCODE)"
    }
    if (Test-Path $Objcopy) {
        Write-Host "OBJCOPY $OutBin"
        & $Objcopy $OutPe -O binary $OutBin
        if ($LASTEXITCODE -ne 0) {
            Fail-Toolchain "objcopy failed for $Name"
        }
    }
    Write-Host "OK: $OutPe" -ForegroundColor Green
}

$HelloC = Join-Path $KosPosix "examples\hello.c"
$EchoC = Join-Path $KosPosix "examples\tcp_echo.c"
$SelfTestC = Join-Path $KosPosix "examples\kos_posix_test.c"
$KosPosixSrc = @(
    (Join-Path $KosPosix "src\kos_socket.c")
    (Join-Path $KosPosix "src\kos_fcntl.c")
    (Join-Path $KosPosix "src\kos_select.c")
    (Join-Path $KosPosix "src\kos_entropy.c")
    (Join-Path $KosPosix "src\kos_passwd.c")
    (Join-Path $KosPosix "src\kos_process.c")
    (Join-Path $KosPosix "src\kos_pty.c")
)

Build-App "hello" @($HelloC)
Build-App "tcp_echo" @($KosPosixSrc[0], $EchoC)
Build-App "kos_posix_test" @($KosPosixSrc + $SelfTestC)

Write-Host "Artifacts in: $OutDir"
Write-Host "Deploy tcp_echo (PE or .bin) to KolibriOS; needs /sys/lib libc.dll (or equivalent)."
