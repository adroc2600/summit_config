@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "root=%~dp0"
set "out=%TEMP%\Summit Studio Test %RANDOM%-%RANDOM%"
mkdir "%out%" || goto failed
echo Running offline protocol and capture tests...
pushd "%out%" || goto failed
"%root%checks\summit_tests.exe" tested.txt
if not "%errorlevel%"=="0" goto popfailed
"%root%checks\capture_tests.exe"
if not "%errorlevel%"=="0" goto popfailed
popd
echo Running the offline editor test...
start "" /wait "Summit Studio.exe" --smoke-test "%out%"
if not "%errorlevel%"=="0" goto failed
if not exist "%out%\summit.png" goto failed
echo Passed. Panel snapshots are in "%out%".
pause
exit /b 0
:popfailed
popd
:failed
echo Test failed. Check the app and any snapshots in "%out%".
pause
exit /b 1
