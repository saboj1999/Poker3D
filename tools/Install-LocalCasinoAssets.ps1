param(
    [Parameter(Mandatory)][string]$AuthorizedRuntimeRoot,
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$IncludeGunther,
    [switch]$Deco,
    [switch]$ReleaseV010,
    [string]$UpperWallV032OverlayRoot
)

$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot $(if ($ReleaseV010) { 'LocalCasinoAssets-v0.1.0.json' } elseif ($Deco) { 'LocalCasinoAssets-Deco.json' } else { 'LocalCasinoAssets.json' })) -Raw | ConvertFrom-Json
# Only replace the two approved exact upper GLB paths in the release manifest.
if ($UpperWallV032OverlayRoot) {
    if (!$ReleaseV010) { throw 'Upper wall v032 overlay requires -ReleaseV010.' }
    $repair = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UpperWallV032RuntimeAssets.json') -Raw | ConvertFrom-Json
    $overlay = (Resolve-Path -LiteralPath $UpperWallV032OverlayRoot).Path
    foreach ($asset in $repair.required_assets.PSObject.Properties) {
        $rows = @($manifest | Where-Object { $_.path -ceq $asset.Name })
        if ($rows.Count -ne 1 -or $rows[0].sha256 -ne $repair.base_assets.($asset.Name)) { throw "Unexpected base upper asset: $($asset.Name)" }
        $rows[0].sha256 = $asset.Value
    }
}
$files = $manifest | Where-Object { $_.group -eq 'casino' -or $IncludeGunther }
$source = (Resolve-Path -LiteralPath $AuthorizedRuntimeRoot).Path
$target = (Resolve-Path -LiteralPath $GameRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $target "caldera.toml") -PathType Leaf) -or
    (Test-Path -LiteralPath (Join-Path $target ".git"))) {
    throw "GameRoot must be the built runtime directory, not a source checkout."
}
$exe = Join-Path $target 'Poker3D.exe'
if (Test-Path -LiteralPath $exe -PathType Leaf) {
    $hasRepair = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exe)).Contains('POKER3D_UPPER_WALL_V032')
    if ($hasRepair -ne [bool]$UpperWallV032OverlayRoot) { throw 'Matching v032 source-built executable and exact overlay must be installed together.' }
} elseif ($UpperWallV032OverlayRoot) { throw 'Build the matching v032 executable before installing overlay.' }
# Validate every file before copying any of them.
foreach ($file in $files) {
    $from = Join-Path $(if ($UpperWallV032OverlayRoot -and $repair.required_assets.PSObject.Properties.Name -ccontains $file.path) { $overlay } else { $source }) $file.path
    if (!(Test-Path -LiteralPath $from -PathType Leaf) -or
        (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash -ne $file.sha256) {
        throw "Missing or different local runtime asset: $($file.path)"
    }
}
foreach ($file in $files) {
    $from = Join-Path $(if ($UpperWallV032OverlayRoot -and $repair.required_assets.PSObject.Properties.Name -ccontains $file.path) { $overlay } else { $source }) $file.path
    $to = Join-Path $target $file.path
    if ($from -eq $to) { continue }
    [void](New-Item -ItemType Directory -Force -Path (Split-Path $to))
    Copy-Item -LiteralPath $from -Destination $to
    if ((Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash -ne $file.sha256) { throw "Installed hash mismatch: $($file.path)" }
}
Write-Output "Verified and provisioned $(@($files).Count) local runtime assets."
