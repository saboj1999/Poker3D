param(
    [Parameter(Mandatory)][string]$AuthorizedRuntimeRoot,
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$IncludeGunther,
    [switch]$Deco,
    [switch]$ReleaseV010,
    [string]$PhysicalPortalSeamOverlayRoot
)

$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot $(if ($ReleaseV010) { 'LocalCasinoAssets-v0.1.0.json' } elseif ($Deco) { 'LocalCasinoAssets-Deco.json' } else { 'LocalCasinoAssets.json' })) -Raw | ConvertFrom-Json
# This source changes authoritative support and must use the exact matching wing pair.
if (!$ReleaseV010 -or !$PhysicalPortalSeamOverlayRoot) {
    throw 'Physical portal seam source requires -ReleaseV010 and -PhysicalPortalSeamOverlayRoot (the overlay caldera directory).'
}
$seam = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UpperPortalSeamRuntimeAssets.json') -Raw | ConvertFrom-Json
$seamOverlay = (Resolve-Path -LiteralPath $PhysicalPortalSeamOverlayRoot).Path
if (@($seam.required_assets.PSObject.Properties).Count -ne 2) { throw 'Invalid physical portal seam asset contract.' }
foreach ($asset in $seam.required_assets.PSObject.Properties) {
    $rows = @($manifest | Where-Object { $_.path -ceq $asset.Name })
    if ($rows.Count -ne 1 -or $rows[0].sha256 -cne $asset.Value.sha256) { throw "Physical portal seam manifest mismatch: $($asset.Name)" }
}
$files = $manifest | Where-Object { $_.group -eq 'casino' -or $IncludeGunther }
$source = (Resolve-Path -LiteralPath $AuthorizedRuntimeRoot).Path
$target = (Resolve-Path -LiteralPath $GameRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $target "caldera.toml") -PathType Leaf) -or
    (Test-Path -LiteralPath (Join-Path $target ".git"))) {
    throw "GameRoot must be the built runtime directory, not a source checkout."
}
$exe = Join-Path $target 'Poker3D.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf) -or -not ([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exe)).Contains($seam.marker))) {
    throw 'Build the matching physical portal seam executable before installing exact wing assets.'
}
# Validate every file before copying any of them.
foreach ($file in $files) {
    $from = Join-Path $(if ($seam.required_assets.PSObject.Properties.Name -ccontains $file.path) { $seamOverlay } else { $source }) $file.path
    if (!(Test-Path -LiteralPath $from -PathType Leaf) -or
        (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash -ne $file.sha256) {
        throw "Missing or different local runtime asset: $($file.path)"
    }
    if ($seam.required_assets.PSObject.Properties.Name -ccontains $file.path) {
        $candidate = Get-Item -LiteralPath $from
        if ($candidate.LinkType -or $candidate.Length -ne $seam.required_assets.($file.path).bytes) {
            throw "Physical portal seam source length/link mismatch: $($file.path)"
        }
    }
}
foreach ($file in $files) {
    $from = Join-Path $(if ($seam.required_assets.PSObject.Properties.Name -ccontains $file.path) { $seamOverlay } else { $source }) $file.path
    $to = Join-Path $target $file.path
    if ($from -eq $to) { continue }
    [void](New-Item -ItemType Directory -Force -Path (Split-Path $to))
    Copy-Item -LiteralPath $from -Destination $to
}
foreach ($asset in $seam.required_assets.PSObject.Properties) {
    $installed = Get-Item -LiteralPath (Join-Path $target $asset.Name)
    if ($installed.LinkType -or $installed.Length -ne $asset.Value.bytes -or
        (Get-FileHash -LiteralPath $installed.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.Value.sha256) {
        throw "Physical portal seam installed hash failed: $($asset.Name)"
    }
}
Write-Output "Verified and provisioned $(@($files).Count) local runtime assets."
