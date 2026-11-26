@echo off
rem ===========================================================================
rem  build_gui.bat - build the Win32 GUI version -> bin\tictactoe_gui.exe
rem ===========================================================================
pushd "%~dp0.."
call "build\msvc-env.bat"
if errorlevel 1 goto :err
cl /nologo /utf-8 /O2 /W4 /D_CRT_SECURE_NO_WARNINGS src\tictactoe_gui.c /Fe:bin\tictactoe_gui.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib
if errorlevel 1 goto :err
echo [OK] bin\tictactoe_gui.exe
popd
exit /b 0
:err
popd
exit /b 1
