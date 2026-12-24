@echo off
setlocal
pushd "%~dp0" || exit /b 1
echo Poker3D private Steam playtest - Host
echo Collect SteamID64s for up to three friends before starting.
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -Command "$ids=@((Read-Host 'Enter 1-3 friends SteamID64s, separated by spaces').Trim() -split '\s+' | Where-Object {$_}); if($ids.Count -lt 1 -or $ids.Count -gt 3 -or @($ids | Where-Object {$_ -notmatch '^[0-9]{17}$'}).Count -ne 0 -or @($ids | Select-Object -Unique).Count -ne $ids.Count){Write-Error 'Enter one, two, or three different 17-digit SteamID64s.'; exit 2}; & '.\Poker3D.exe' --host @ids; exit $LASTEXITCODE"
set "rc=%ERRORLEVEL%"
if not "%rc%"=="0" (
    echo Poker3D host exited with code %rc%.
    pause
)
popd
exit /b %rc%
