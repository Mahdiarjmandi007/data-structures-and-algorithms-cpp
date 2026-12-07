@echo off
setlocal
call "%~dp0Launcher\build_launcher.bat" || exit /b 1
start "" "%~dp0Launcher\launcher.exe"
