@echo off
setlocal
pushd "%~dp0" || exit /b 1
"%~dp0Poker3D.exe" --bubble-craps-solo
set "previewExit=%errorlevel%"
popd
if not "%previewExit%"=="0" (
  echo Poker3D solo Bubble Craps exited with code %previewExit%.
  pause
)
exit /b %previewExit%
