param(
    [Parameter(Mandatory)][string]$AuthorizedRuntimeRoot,
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$IncludeGunther,
    [switch]$Deco,
    [switch]$ReleaseV010,
    [switch]$IncludeChipLooksV003High
)

$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot $(if ($ReleaseV010) { 'LocalCasinoAssets-v0.1.0.json' } elseif ($Deco) { 'LocalCasinoAssets-Deco.json' } else { 'LocalCasinoAssets.json' })) -Raw | ConvertFrom-Json
$files = $manifest | Where-Object { $_.group -eq 'casino' -or $IncludeGunther }
$source = (Resolve-Path -LiteralPath $AuthorizedRuntimeRoot).Path
$target = (Resolve-Path -LiteralPath $GameRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $target "caldera.toml") -PathType Leaf) -or
    (Test-Path -LiteralPath (Join-Path $target ".git"))) {
    throw "GameRoot must be the built runtime directory, not a source checkout."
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
    $from = Join-Path $source $file.path
    if (!(Test-Path -LiteralPath $from -PathType Leaf) -or
        (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash -ne $file.sha256) {
        throw "Missing or different local runtime asset: $($file.path)"
    }
}
foreach ($file in $files) {
    $from = Join-Path $source $file.path
    $to = Join-Path $target $file.path
    if ($from -eq $to) { continue }
    [void](New-Item -ItemType Directory -Force -Path (Split-Path $to))
    Copy-Item -LiteralPath $from -Destination $to
}
if ($IncludeChipLooksV003High) {
    # Verify exact bytes in the actual runtime after copying, not only source.
    $null = @(Get-VerifiedHighChipArt $highManifest $target)
}
Write-Output "Verified and provisioned $(@($files).Count) local runtime assets."
