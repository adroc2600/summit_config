@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "dist\Windows-x64\Summit Studio.exe" (
    call Build.cmd || exit /b 1
)
start "" "dist\Windows-x64\Summit Studio.exe"
