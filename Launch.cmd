@echo off
setlocal
cd /d "%~dp0" || exit /b 1
where cmake.exe >nul 2>&1 || (
    echo Run from a Visual Studio Developer Command Prompt or open the extracted Windows ZIP.
    exit /b 1
)
cmake -Daction=launch "-Dyear=%~1" -P tools/windows/build.cmake || exit /b 1
start "" "dist\Windows-x64\Summit Studio.exe"
