@echo off
setlocal
cd /d "%~dp0" || exit /b 1
where cmake.exe >nul 2>&1 || (
    echo Install CMake 3.22+ on PATH or use the VS 2022 Developer Command Prompt.
    exit /b 1
)
cmake -P tools/windows/setup.cmake || exit /b 1
cmake -S . -B build-win11 -G "Visual Studio 17 2022" -A x64 -DSUMMIT_DESKTOP=ON -DBUILD_TESTING=ON || exit /b 1
