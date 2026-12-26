@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -Command "$song=Join-Path (Get-Location).Path 'jukebox\crackmas-tree.wav'; if(!(Test-Path -LiteralPath $song -PathType Leaf)){throw 'Missing private jukebox track'}; $catalog=Join-Path $env:TEMP ('Poker3D-'+[guid]::NewGuid().ToString('N')+'.tsv'); try { $tab=[char]9; [IO.File]::WriteAllText($catalog,('crackmas-tree'+$tab+'Crackmas Tree'+$tab+$song),[Text.UTF8Encoding]::new($false)); $env:POKER3D_LOCAL_JUKEBOX=$catalog; $p=Start-Process -FilePath (Join-Path (Get-Location).Path 'Poker3D.exe') -WorkingDirectory (Get-Location).Path -WindowStyle Normal -PassThru; $p.WaitForExit(); exit $p.ExitCode } finally { if(Test-Path -LiteralPath $catalog){Remove-Item -LiteralPath $catalog} }"
exit /b %ERRORLEVEL%
