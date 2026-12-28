@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "POKER3D_ENABLE_PINBALL=1"
set "POKER3D_ENABLE_CRAPS_SOLO=1"
"%~dp0Poker3D.exe" --casino-interior
set "previewExit=%errorlevel%"
popd
if not "%previewExit%"=="0" (
  echo Poker3D solo Pinball exited with code %previewExit%.
  pause
)
exit /b %previewExit%
