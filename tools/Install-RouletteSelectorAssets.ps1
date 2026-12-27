param([Parameter(Mandatory)][string]$AuthorizedOverlayRoot,[Parameter(Mandatory)][string]$GameRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'RouletteSelectorRuntime.ps1')
$source=(Resolve-Path -LiteralPath $AuthorizedOverlayRoot).Path
$target=(Resolve-Path -LiteralPath $GameRoot).Path
if ((Test-Path -LiteralPath (Join-Path $target '.git')) -or !(Test-Path -LiteralPath (Join-Path $target 'caldera.toml') -PathType Leaf)){throw 'GameRoot must be built runtime, not source checkout'}
$rows=@(Get-RouletteSelectorRuntimeManifest)
Assert-RouletteSelectorRuntimeFiles $source $rows
foreach($r in $rows){
    $from=Join-Path $source $r.path; $to=Join-Path $target $r.path
    if($from -eq $to){continue}
    [void](New-Item -ItemType Directory -Force -Path (Split-Path $to))
    Copy-Item -LiteralPath $from -Destination $to
}
Assert-RouletteSelectorRuntimeFiles $target $rows
Write-Output 'Verified and installed all 27 approved roulette-only textures; original poker assets unchanged.'
