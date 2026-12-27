param(
    [Parameter(Mandatory)][string]$AuthorizedRuntimeRoot,
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$IncludeGunther,
    [switch]$Deco,
    [switch]$ReleaseV010,
    [switch]$GuntherV059Full
)

$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot $(if ($ReleaseV010) { 'LocalCasinoAssets-v0.1.0.json' } elseif ($Deco) { 'LocalCasinoAssets-Deco.json' } else { 'LocalCasinoAssets.json' })) -Raw | ConvertFrom-Json
$files = @($manifest | Where-Object { $_.group -eq 'casino' -or $IncludeGunther })
if ($GuntherV059Full) {
    if (!$ReleaseV010 -or !$IncludeGunther -or $Deco) { throw 'Use -ReleaseV010 -IncludeGunther -GuntherV059Full for the separately built opt-in profile.' }
    $replacement = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'LocalCasinoAssets-GuntherV059.json') -Raw | ConvertFrom-Json)
    $paths = @($replacement | ForEach-Object { $_.path })
    $files = @($files | Where-Object { $paths -notcontains $_.path }) + $replacement
}
$source = (Resolve-Path -LiteralPath $AuthorizedRuntimeRoot).Path
$target = (Resolve-Path -LiteralPath $GameRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $target "caldera.toml") -PathType Leaf) -or
    (Test-Path -LiteralPath (Join-Path $target ".git"))) {
    throw "GameRoot must be the built runtime directory, not a source checkout."
}
. (Join-Path $PSScriptRoot 'GuntherFullProfile.ps1')
$fullBuild = Test-GuntherV059FullProfile $target
if ([bool]$GuntherV059Full -ne [bool]$fullBuild) { throw 'Gunther v059 profile/build mismatch. Use a separate opt-in build and exact authorized runtime overlay; never mix baseline and v059.' }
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
if ($GuntherV059Full) {
    foreach ($file in $files) {
        $to=Join-Path $target $file.path
        if (!(Test-Path -LiteralPath $to -PathType Leaf) -or (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash -ne $file.sha256) {
            throw "Gunther profiling runtime post-copy verification failed: $($file.path)"
        }
    }
}
Write-Output "Verified and provisioned $(@($files).Count) local runtime assets."
