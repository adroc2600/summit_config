@echo off
setlocal
cd /d "%~dp0" || exit /b 1
call Build.cmd || exit /b 1
ctest --test-dir build-win11 -C Release --output-on-failure --no-tests=error || exit /b 1
