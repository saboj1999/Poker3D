# Exact private runtime overlay, separate from original release/poker assets.
function Get-RouletteSelectorRuntimeManifest {
    $m=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RouletteSelectorAssets.json') -Raw | ConvertFrom-Json
    $rows=@($m.files); $seen=New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
    if($rows.Count -ne 27){throw 'Expected 27 approved selector textures'}
    foreach($r in $rows){
        if($r.path -cnotmatch '^assets/textures/(roulette-v003-b-[a-z]+-(face|side)|hud-roulette-chip-[0-9]+)\.png$' -or
           $r.sha256 -cnotmatch '^[a-f0-9]{64}$' -or !$seen.Add([string]$r.path)){throw "Invalid roulette selector manifest path: $($r.path)"}
    }
    return $rows
}
function Assert-RouletteSelectorRuntimeFiles([string]$Root,$Rows){
    $rootPath=(Resolve-Path -LiteralPath $Root).Path
    foreach($r in $Rows){
        $p=Join-Path $rootPath $r.path
        if(!(Test-Path -LiteralPath $p -PathType Leaf) -or ((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
           (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -ne $r.sha256){throw "Missing or changed roulette selector art: $($r.path)"}
    }
}
function Test-RouletteSelectorBinary([string]$ExePath){
    return [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($ExePath)).Contains('POKER3D_ROULETTE_SELECTOR_V001')
}
