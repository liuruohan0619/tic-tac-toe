@echo off
rem ===========================================================================
rem  msvc-env.bat - prepare the MSVC build environment (called by build*.bat)
rem
rem  Order: manual toolchain setup first (fast, no registry access),
rem          then the official vcvars64.bat as a fallback.
rem ===========================================================================
set "MSVC_READY="
set "VSROOT="

rem ---- 1) locate Visual Studio ----
for %%D in (
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise"
    "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools"
    "%ProgramFiles%\Microsoft Visual Studio\18\Insiders"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Community"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Professional"
) do (
    if exist "%%~D\VC\Auxiliary\Build\vcvars64.bat" if not defined VSROOT set "VSROOT=%%~D"
)

rem ---- 2) set up the toolchain by hand ----
if defined VSROOT call :setup_manual
if defined MSVC_READY goto :done

rem ---- 3) fallback: official vcvars64.bat ----
if defined VSROOT (
    call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    where cl >nul 2>&1
    if not errorlevel 1 set "MSVC_READY=1"
)
if defined MSVC_READY goto :done
goto :fail

:setup_manual
set "VCTVER="
for /f "delims=" %%D in ('dir /b /o-n "%VSROOT%\VC\Tools\MSVC"') do if not defined VCTVER set "VCTVER=%%D"
set "SDKVER="
for /f "delims=" %%D in ('dir /b /o-n "%ProgramFiles(x86)%\Windows Kits\10\Include"') do if not defined SDKVER set "SDKVER=%%D"
if not defined VCTVER exit /b 1
if not defined SDKVER exit /b 1
set "VCDIR=%VSROOT%\VC\Tools\MSVC\%VCTVER%"
set "SDK=%ProgramFiles(x86)%\Windows Kits\10"
set "INCLUDE=%VCDIR%\include;%SDK%\Include\%SDKVER%\ucrt;%SDK%\Include\%SDKVER%\um;%SDK%\Include\%SDKVER%\shared"
set "LIB=%VCDIR%\lib\x64;%SDK%\Lib\%SDKVER%\um\x64;%SDK%\Lib\%SDKVER%\ucrt\x64"
set "PATH=%VCDIR%\bin\Hostx64\x64;%PATH%"
where cl >nul 2>&1
if not errorlevel 1 set "MSVC_READY=1"
exit /b 0

:fail
echo [ERROR] Visual Studio (MSVC) not found.
echo         Install VS 2022, or build with MinGW/GCC instead:
echo         gcc -std=c99 -O2 src\tictactoe.c -o tictactoe.exe
exit /b 1

:done
exit /b 0
