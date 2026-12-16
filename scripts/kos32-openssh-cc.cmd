@echo off
setlocal EnableDelayedExpansion
set "ARGS=%*"

if "%~1"=="--version" goto version
if "%~1"=="-v" goto version
if "%~1"=="-V" goto version
if "%~1"=="-qversion" goto version
if "%~1"=="-version" goto version

echo %ARGS% | findstr /i " -c " >nul
if not errorlevel 1 goto compile

echo %ARGS% | findstr /i "conftest" >nul
if not errorlevel 1 if exist conftest.c goto conftest

:compile
"C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\kos32-gcc.exe" %*
exit /b %ERRORLEVEL%

:version
"C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\kos32-gcc.exe" --version
exit /b 0

:conftest
set GCC=C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\kos32-gcc.exe
set LD=C:\environments\kos32-gcc\msys\home\autobuild\tools\win32\bin\kos32-ld.exe
set "REPO=%~dp0.."
set LDS=%REPO%\third_party\kolibrios\contrib\sdk\sources\newlib\app-dynamic.lds
set SDKLIB=C:\environments\kos32-sdk\lib
set VENDOR=%REPO%\third_party\kolibrios\contrib\sdk\lib

set "F=%*"
set "F=!F:conftest.c=!"
set "F=!F:conftest=!"

del /f /q conftest-kos.o conftest-kos.exe conftest 2>nul
"%GCC%" !F! -c -o conftest-kos.o conftest.c
if errorlevel 1 exit /b 1
"%LD%" -static -S -T "%LDS%" --image-base 0 -L "%SDKLIB%" -L "%VENDOR%" -o conftest-kos.exe conftest-kos.o -lgcc -lc.dll -ldll
if errorlevel 1 exit /b 1
copy /y conftest-kos.exe conftest >nul
exit /b 0