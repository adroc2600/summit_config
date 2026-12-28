@echo off
setlocal
cd /d "%~dp0" || exit /b 1
call Setup.cmd || exit /b 1
cmake --build build-win11 --config Release --parallel 4 || exit /b 1
cmake --install build-win11 --config Release --prefix dist/Windows-x64 --component Summit || exit /b 1
cmake -E chdir dist cmake -E tar cf "Summit Studio Windows x64.zip" --format=zip Windows-x64 || exit /b 1
echo Built dist\Windows-x64\Summit Studio.exe
