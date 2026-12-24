@echo off
setlocal
pushd "%~dp0" || exit /b 1
echo Poker3D private Steam playtest - Join
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -Command "$id=(Read-Host 'Enter the host SteamID64').Trim(); if($id -notmatch '^[0-9]{17}$'){Write-Error 'Enter the host 17-digit SteamID64.'; exit 2}; & '.\Poker3D.exe' --join $id; exit $LASTEXITCODE"
set "rc=%ERRORLEVEL%"
if not "%rc%"=="0" (
    echo Poker3D join exited with code %rc%.
    pause
)
popd
exit /b %rc%
