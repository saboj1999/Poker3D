param(
    [Parameter(Mandatory)][string]$AuthorizedRuntimeRoot,
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$IncludeGunther,
    [switch]$Deco,
    [switch]$ReleaseV010,
    [switch]$IncludeChipLooksV003High,
    [switch]$BplusGeometry,
    [string]$BplusOverlayRoot,
    [string]$PhysicalPortalSeamOverlayRoot
)

$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot $(if ($ReleaseV010) { 'LocalCasinoAssets-v0.1.0.json' } elseif ($Deco) { 'LocalCasinoAssets-Deco.json' } else { 'LocalCasinoAssets.json' })) -Raw | ConvertFrom-Json
if ($BplusGeometry) {
    if (!$ReleaseV010 -or !$BplusOverlayRoot) { throw 'BplusGeometry requires ReleaseV010 and the exact BplusOverlayRoot.' }
    $overlay = (Resolve-Path -LiteralPath $BplusOverlayRoot).Path
    $bplus = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'BplusRuntimeAssets.json') -Raw | ConvertFrom-Json
    # The approved local geometry dependency replaces exact hashes by path only.
    # Preserve every other authorized runtime file. Stock/closure remain staged.
    $merged = [ordered]@{}
    foreach ($file in $manifest) { if ($bplus.replaced_runtime_paths -cnotcontains $file.path) { $merged[$file.path] = $file } }
    foreach ($asset in $bplus.required_assets.PSObject.Properties) {
        $merged[$asset.Name] = [pscustomobject]@{ path=$asset.Name; sha256=$asset.Value; group='casino'; overlay=$true }
    }
    $manifest = @($merged.Values)
}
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
if ($IncludeChipLooksV003High) {
    . (Join-Path $PSScriptRoot 'Verify-HighChipArt.ps1')
    $highManifest = Join-Path $PSScriptRoot 'ChipLooksV003HighRuntimeAssets.json'
    $highChipArt = @(Get-VerifiedHighChipArt $highManifest $source)
    # Reject an existing conflicting/link destination before any copy.
    foreach ($row in $highChipArt) {
        $to = Join-Path $target $row.path
        if (Test-Path -LiteralPath $to) {
            $existing = Get-Item -LiteralPath $to
            if ($existing.PSIsContainer -or $existing.LinkType -or $existing.Length -ne $row.bytes -or
                (Get-FileHash -LiteralPath $existing.FullName).Hash.ToLowerInvariant() -cne $row.sha256) {
                throw "Existing high chip art destination differs: $($row.path)"
            }
        }
    }
    $files = @($files) + $highChipArt
}
# Validate every file before copying any of them.
foreach ($file in $files) {
    $from = Join-Path $(if ($seam.required_assets.PSObject.Properties.Name -ccontains $file.path) { $seamOverlay } elseif ($BplusGeometry -and $file.overlay) { $overlay } else { $source }) $file.path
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
    $from = Join-Path $(if ($seam.required_assets.PSObject.Properties.Name -ccontains $file.path) { $seamOverlay } elseif ($BplusGeometry -and $file.overlay) { $overlay } else { $source }) $file.path
    $to = Join-Path $target $file.path
    if ($from -eq $to) { continue }
    [void](New-Item -ItemType Directory -Force -Path (Split-Path $to))
    Copy-Item -LiteralPath $from -Destination $to
    if ((Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash -ne $file.sha256) { throw "Installed hash mismatch: $($file.path)" }
}
if ($IncludeChipLooksV003High) {
    # Verify exact bytes in the actual runtime after copying, not only source.
    $null = @(Get-VerifiedHighChipArt $highManifest $target)
}
foreach ($asset in $seam.required_assets.PSObject.Properties) {
    $installed = Get-Item -LiteralPath (Join-Path $target $asset.Name)
    if ($installed.LinkType -or $installed.Length -ne $asset.Value.bytes -or
        (Get-FileHash -LiteralPath $installed.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.Value.sha256) {
        throw "Physical portal seam installed hash failed: $($asset.Name)"
    }
}
Write-Output "Verified and provisioned $(@($files).Count) local runtime assets."
