@echo off
rem ===========================================================================
rem  build.bat - build the console version -> bin\tictactoe.exe
rem ===========================================================================
pushd "%~dp0.."
call "build\msvc-env.bat"
if errorlevel 1 goto :err
cl /nologo /utf-8 /O2 /W4 src\tictactoe.c /Fe:bin\tictactoe.exe
if errorlevel 1 goto :err
echo [OK] bin\tictactoe.exe
popd
exit /b 0
:err
popd
exit /b 1
