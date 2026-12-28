@echo off
setlocal
cd /d "%~dp0" || exit /b 1
where cmake.exe >nul 2>&1 || (
    echo Install CMake on PATH or use a Visual Studio Developer Command Prompt. VS 2026 needs CMake 4.2+.
    exit /b 1
)
cmake -Daction=build "-Dyear=%~1" -P tools/windows/build.cmake || exit /b 1
