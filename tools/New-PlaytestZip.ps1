[CmdletBinding()]
param(
    [string] $ReleaseDir = 'out/win-steam-playtest/Release',
    [string] $ArchivePath,
    [switch] $OfflinePreview,
    [switch] $TitleMenu,
    [string] $VisualStudioRoot,
    [string] $VcpkgShare,
    [switch] $SkipRuntimeCheck,
    [switch] $InventoryOnly,
    [switch] $IncludeGalleryV002,
    [string] $PrivateJukeboxWav,
    [switch] $IncludeSlotsV007,
    [switch] $IncludeDecisionPlaquesV001,
    [switch] $IncludeCardDecksV004,
    [switch] $IncludeChipLooksV003High,
    [switch] $RouletteSelector,
    [switch] $BplusGeometry,
    [switch] $Poker2WallRepairV001,
    [switch] $CombinedInteriorV011,
    [switch] $MapV004,
    [switch] $ReserveCashierV008,
    [switch] $IncludeArchitecturalDecorV002,
    [switch] $IncludeCampaignAdsV007,
    [switch] $IncludePrizeStaticDisplayV001,
    [Alias("IncludePinballV003")] [switch] $IncludePinballV006,
    [switch] $IncludeBubbleSoloV007,
    [switch] $IncludeBubbleMultiV003
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot "PlaytestRuntimeAssets.ps1")
. (Join-Path $PSScriptRoot "RouletteSelectorRuntime.ps1")
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
function Resolve-RepoPath([string] $Path) {
    if ([IO.Path]::IsPathRooted($Path)) { return [IO.Path]::GetFullPath($Path) }
    [IO.Path]::GetFullPath((Join-Path $repo $Path))
}
$release = (Resolve-Path -LiteralPath (Resolve-RepoPath $ReleaseDir)).Path.TrimEnd('\')
if (!$ArchivePath) {
    $label = if ($OfflinePreview) { 'OfflinePreview' } else { 'Playtest' }
    $ArchivePath = "out/dist/Poker3D-$label-$(Get-Date -Format 'yyyyMMdd-HHmmss-fff').zip"
}
if ($TitleMenu -and $OfflinePreview) { throw 'TitleMenu requires the private multiplayer build.' }
$archive = Resolve-RepoPath $ArchivePath
if ([IO.Path]::GetExtension($archive) -ne '.zip') { throw 'ArchivePath must end in .zip.' }
if (Test-Path -LiteralPath $archive) { throw "Archive already exists: $archive" }
if ($archive.StartsWith($release+'\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Do not place the archive inside Release.'
}
$steamIdPath = Join-Path $release 'steam_appid.txt'
$steamDllPath = Join-Path $release 'steam_api64.dll'
if (!$OfflinePreview) {
    if (!(Test-Path -LiteralPath $steamIdPath -PathType Leaf) -or
        !(Test-Path -LiteralPath $steamDllPath -PathType Leaf)) {
        throw 'Steam playtest build required: Release must contain steam_api64.dll and steam_appid.txt.'
    }
    if ((Get-Content -LiteralPath $steamIdPath -Raw).Trim() -ne '480') {
        throw 'This script only packages the private Spacewar (480) development playtest.'
    }
}
$required = @(
    'Poker3D.exe', 'caldera.toml',
    'assets\textures\default_texture.png',
    'assets\models\prize-base\pistol-caldera.glb',
    'assets\models\prize-base\rubber-duck-centered.glb',
    'assets\models\prize-prop-pack\squeaky-hammer-held-handle.glb',
    'assets\models\prize-prop-pack\squeaky-hammer-held-head.glb',
    'assets\audio\roulette-wheel-release.wav',
    'assets\audio\roulette-wheel-roll-fast.wav',
    'assets\audio\roulette-wheel-roll-slow.wav',
    'assets\audio\roulette-wheel-roll-recorded-fast.wav',
    'assets\audio\roulette-wheel-roll-recorded-slow.wav',
    'assets\audio\chip-contact-recorded-01.wav',
    'assets\audio\chip-contact-recorded-02.wav',
    'assets\audio\roulette-wheel-contact.wav',
    'assets\audio\roulette-wheel-pocket.wav',
    'assets\models\poker-table\poker-table-caldera.glb',
    'assets\models\bar-stool\bar-stool-caldera.glb',
    'assets\models\avatar\avatar-eye-caldera.glb',
    'assets\models\pendant\pendant-caldera.glb',
    'assets\models\poker-table\table-shell.glb',
    'assets\models\cashier-counter\cashier-counter-caldera.glb',
    'assets\models\prize-booth\prize-booth-caldera.glb',
    'assets\models\night-shift-jukebox\night-shift-jukebox-caldera.glb',
    'assets\models\room-cat\poker-cat-poses.bin',
    'assets\models\room-cat\food-bowl.glb',
    'assets\models\room-cat\mouse-toy.glb',
    'assets\models\room-cat\water-bowl.glb',
    'assets\models\neon-signs\jackpot.neon',
    'assets\models\neon-signs\white-house.neon',
    'assets\models\neon-signs\love.neon',
    'assets\textures\poker-cat-atlas.png',
    'assets\textures\hud-cash.png',
    'assets\textures\hud-chips.png',
    'assets\textures\hud-neutral-atlas.png',
    'assets\textures\hud-chess-pieces.png',
    'assets\textures\hud-inventory-atlas.png',
    'assets\textures\poker3d-holdem-atlas.png',
    'assets\textures\hud-poker-card-atlas.png',
    'assets\textures\avatar-red-player-color.png',
    'assets\textures\avatar-patron-grey-1.png',
    'assets\textures\avatar-patron-grey-2.png',
    'assets\textures\avatar-patron-grey-3.png',
    'assets\textures\avatar-blue-player-color.png',
    'assets\textures\avatar-yellow-player-color.png',
    'assets\textures\avatar-purple-player-color.png',
    'assets\compiled_shaders\graphics\shaders\pipelines\basic.vert.spv',
    'assets\compiled_shaders\graphics\shaders\pipelines\basic.frag.spv',
    'assets\compiled_shaders\graphics\shaders\pipelines\physics_debug.vert.spv',
    'assets\compiled_shaders\graphics\shaders\pipelines\physics_debug.frag.spv',
    'assets\compiled_shaders\graphics\shaders\pipelines\shadow.vert.spv',
    'assets\compiled_shaders\physics\shaders\compute\physics_step.comp.spv'
)
$prizeVisuals = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'PrizeV006Assets.txt'))
if ($prizeVisuals.Count -ne 95 -or @($prizeVisuals | Sort-Object -Unique).Count -ne 95 -or
    @($prizeVisuals | Where-Object { $_ -notmatch '^assets/(models/prize-items/[a-z0-9-]+\.glb|textures/[a-z0-9_.-]+\.png)$' }).Count) {
    throw 'Invalid Prize v006 asset allowlist'
}
$required += @($prizeVisuals | ForEach-Object { $_.Replace('/','\') })

# Prize detail is texture-only, but both old art and an incomplete overlay must
# fail the exact current release packaging check before any shipping copy.
# Only exact approved arcade resources, never the unique per-session files or browser profile.
$arcadeBinary = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains('POKER3D_CASINO_NEON_DISPATCH_V002')
if ($arcadeBinary) {
    $arcadeRows = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'CasinoArcadeV002Runtime.json') -Raw | ConvertFrom-Json)
    if ($arcadeRows.Count -ne 13) { throw 'Incomplete Neon Dispatch arcade manifest' }
    foreach ($row in $arcadeRows) {
        if ($row.path -cnotmatch '^assets/arcade/(bridge/Bridge\.cjs|cartridge/(cartridge\.json|src/(game\.js|host\.js|screen\.css|screen\.html))|arcade-audio/(start|pickup|delivery|jam|hit|clear|game-over)\.wav)$') { throw 'Unexpected arcade asset' }
        $f = Get-Item -LiteralPath (Join-Path $release $row.path) -ErrorAction Stop
        if ($f.LinkType -or $f.Length -ne $row.bytes -or (Get-FileHash -LiteralPath $f.FullName).Hash.ToLowerInvariant() -cne $row.sha256) { throw "Arcade asset mismatch: $($row.path)" }
    }
    $playtestRuntimeNames += @($arcadeRows.path)
    $required += @($arcadeRows | ForEach-Object { $_.path.Replace('/','\') })
}
$prizeDetailManifest = Join-Path $PSScriptRoot 'PrizeDetailV007RuntimeAssets.json'
if ((Get-FileHash -LiteralPath $prizeDetailManifest -Algorithm SHA256).Hash.ToLowerInvariant() -cne '47cfc5565a938b96066e71cdbfb4eea76482db1d18a37f7be7e22cb2013b14a3') {
    throw 'Prize detail manifest differs from approved texture catalogue.'
}
$prizeDetail = @(Get-Content -LiteralPath $prizeDetailManifest -Raw | ConvertFrom-Json)
$prizeDetailPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
if ($prizeDetail.Count -ne 19) { throw 'Prize detail requires all nineteen approved textures.' }
foreach ($asset in $prizeDetail) {
    if ($asset.path -cnotmatch '^assets/textures/[a-z0-9_.-]+\.png$' -or $prizeVisuals -cnotcontains $asset.path -or !$prizeDetailPaths.Add($asset.path)) {
        throw 'Unexpected Prize detail path.'
    }
    $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) {
        throw "Prize detail runtime differs: $($asset.path). Apply exact PrizeDetailV007 overlay before packaging."
    }
}

foreach ($item in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $release $item) -PathType Leaf)) {
        throw "Required runtime file missing: $item"
    }
}


# The CAT1 UV layout and RGB/spec atlas are an inseparable release pair.
$guntherPaths = @('assets/models/room-cat/poker-cat-poses.bin','assets/models/room-cat/cat-pose-manifest.json','assets/textures/poker-cat-atlas.png')
$guntherPins = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'LocalCasinoAssets-v0.1.0.json') -Raw | ConvertFrom-Json | Where-Object { $guntherPaths -ccontains $_.path })
foreach ($path in $guntherPaths) {
    $pin = @($guntherPins | Where-Object { $_.path -ceq $path })
    if ($pin.Count -ne 1) { throw "Missing or duplicate Gunther release pin: $path" }
    $actual = (Get-FileHash -LiteralPath (Join-Path $release $path) -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -cne $pin[0].sha256) { throw "Gunther cache/atlas mismatch: $path. Install the matching authorized release pair before packaging." }
}

# Require the matching binary and exact private assets; refuse to package an asset-incomplete bar binary.
$bplus = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'BplusRuntimeAssets.json') -Raw | ConvertFrom-Json
$exeBytes = [IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))
$hasBplus = [Text.Encoding]::ASCII.GetString($exeBytes).Contains($bplus.marker)
if (!$hasBplus -or !$BplusGeometry) { throw 'B+ cabinet stock requires the matching binary and -BplusGeometry flag.' }
# Final, explicit additional visual profile; historical input manifests stay immutable.
$combinedRows = @()
$combinedDependencies = @()
if ($CombinedInteriorV011) {
    if (!$Poker2WallRepairV001 -or !$BplusGeometry) { throw 'Combined interior requires the exact B+ and Poker2 baseline.' }
    $combinedManifest = Join-Path $PSScriptRoot 'CombinedInteriorV011.json'
    if ((Get-FileHash -LiteralPath $combinedManifest -Algorithm SHA256).Hash.ToLowerInvariant() -cne '351106c9a5383fd27ef8fb259ca2fc81a355dd1082c72b2a181f271f06ceba27') { throw 'Combined interior reviewed manifest differs.' }
    $common = Get-Content -LiteralPath $combinedManifest -Raw | ConvertFrom-Json
    $combinedRows = @($common.assets)
    $combinedDependencies = @($common.dependencies)
    $exeText = [Text.Encoding]::ASCII.GetString($exeBytes)
    foreach ($marker in @($common.marker)+@($common.required_markers)) { if (!$exeText.Contains($marker)) { throw "Combined interior binary lacks $marker" } }
    foreach ($asset in $combinedRows) {
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.LinkType -or $file.PSIsContainer -or $file.Length -ne $asset.candidate.bytes -or (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $asset.candidate.sha256) { throw "Combined interior exact postimage missing: $($asset.path)" }
    }
    foreach ($asset in $combinedDependencies) {
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.LinkType -or $file.PSIsContainer -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Combined interior dependency differs: $($asset.path)" }
    }
    $required += @((@($combinedRows.path) + @($combinedDependencies.path)) | ForEach-Object { $_.Replace('/','\') })
}
# Rewrite only transient explicitly known prior pins for the selected final profile.
function Use-CombinedInteriorPin($Rows) {
    if (!$CombinedInteriorV011) { return }
    foreach ($row in $Rows) {
        $match = @($combinedRows | Where-Object { $_.path -ceq $row.path })
        if ($match.Count -eq 0) { continue }
        if ($match.Count -ne 1 -or $row.sha256 -cne $match[0].prior.sha256 -or $row.bytes -ne $match[0].prior.bytes) { throw "Unexpected historical combined interior dependency: $($row.path)" }
        $row.sha256 = $match[0].candidate.sha256
        $row.bytes = $match[0].candidate.bytes
    }
}
# Optional exact visual overlay is layered after either reviewed B+ archive.
# Never alter the upstream 325-file archive/manifest or accept a loose hash.
function Use-Poker2ReviewedShellPin($Rows) {
    if (!$Poker2WallRepairV001) { return }
    foreach ($row in $Rows) {
        if ($row.path -ceq $poker2Repair.path) {
            if ($row.sha256 -cne $poker2Repair.prior.sha256 -or $row.bytes -ne $poker2Repair.prior.bytes) {
                throw 'Poker2 repair dependency disagrees with exact prior lower shell.'
            }
            $row.sha256 = $poker2Repair.candidate.sha256
            $row.bytes = $poker2Repair.candidate.bytes
        }
    }
}
if ($Poker2WallRepairV001) {
    $repairManifestPath = Join-Path $PSScriptRoot 'Poker2WallRepairV001Manifest.json'
    if ((Get-FileHash -LiteralPath $repairManifestPath -Algorithm SHA256).Hash.ToLowerInvariant() -cne '5ae0c3c1609324127a0e31ecb7fa83fb06c8474553a10ddd37b9937e7aa466f2') { throw 'Poker2 repair exact manifest differs.' }
    $poker2Repair = Get-Content -LiteralPath $repairManifestPath -Raw | ConvertFrom-Json
    if ($poker2Repair.path -cne 'assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb' -or
        $poker2Repair.prior.sha256 -cne '5e49294210871d95e2100b1dd3c9cd9c8b981798280cee58ae4b4b5d4bf2d5f1' -or
        $poker2Repair.candidate.sha256 -cne 'a90e3060cd66d32cb4bca0aaa7871a60b73d6b07169e24ed6dc4a573a322e22c' -or
        $poker2Repair.prior.bytes -ne 839600 -or $poker2Repair.candidate.bytes -ne 905476 -or @($poker2Repair.dependencies).Count -ne 9 -or
        !$BplusGeometry -or !([Text.Encoding]::ASCII.GetString($exeBytes).Contains($poker2Repair.marker))) {
        throw 'Poker2 wall repair requires exact reviewed layer and matching compatible build.'
    }
    $pin = $bplus.required_assets.PSObject.Properties[$poker2Repair.path]
    if (!$pin -or $pin.Value -cne $poker2Repair.prior.sha256) { throw 'Unexpected B+ lower-shell baseline.' }
    foreach ($dep in $poker2Repair.dependencies) {
        $oldPin = $bplus.required_assets.PSObject.Properties[$dep.path]
        if (!$oldPin -or $oldPin.Value -cne $dep.sha256) { throw 'Poker2 repair texture pin differs from B+.' }
    }
    $wall = Get-Item -LiteralPath (Join-Path $release $poker2Repair.path)
    $wallPin = $poker2Repair.candidate
    if ($CombinedInteriorV011) {
        $row = @($combinedRows | Where-Object { $_.path -ceq $poker2Repair.path })
        if ($row.Count -ne 1 -or $row[0].prior.sha256 -cne $wallPin.sha256 -or $row[0].prior.bytes -ne $wallPin.bytes) { throw 'Combined lower shell dependency disagrees.' }
        $wallPin = $row[0].candidate
    }
    if ($wall.PSIsContainer -or ($wall.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $wall.Length -ne $wallPin.bytes) { throw 'Poker2 repair shell is missing or differs.' }
    $pin.Value = $wallPin.sha256
}
if ($BplusGeometry) {
    foreach ($asset in $bplus.required_assets.PSObject.Properties) {
        $bplusPath = Join-Path $release $asset.Name
        if (!(Test-Path -LiteralPath $bplusPath -PathType Leaf) -or
            (Get-FileHash -LiteralPath $bplusPath -Algorithm SHA256).Hash -ne $asset.Value) {
            throw "B+ geometry asset missing or differs: $($asset.Name)"
        }
        if (!(Test-PlaytestRuntimeAsset $asset.Name)) { throw "B+ asset policy excluded: $($asset.Name)" }
        $required += $asset.Name.Replace('/','\')
    }
}
if ($IncludeSlotsV007) {
    if (!$TitleMenu -or $OfflinePreview -or $InventoryOnly) { throw 'Slots require the private Steam title-menu build.' }
    $slotManifest = Join-Path $PSScriptRoot 'LocalSlotAssets-v007.json'
    $slots = @(Get-Content -LiteralPath $slotManifest -Raw | ConvertFrom-Json)
    $slotMarker = 'assets/models/slots-v007-dynamic/runtime-installed.sha256'
    $slotDigest = '19e260ca65a3969250ae2e24bbcaa56257a7a26e282e73d417c745ac32e01e42'
    if ((Get-FileHash -LiteralPath $slotManifest -Algorithm SHA256).Hash.ToLowerInvariant() -cne $slotDigest) { throw 'Slot runtime manifest differs from the verified catalogue.' }
    $marker = @(Get-Content -LiteralPath (Join-Path $release $slotMarker))
    if ($slots.Count -ne 255 -or $marker.Count -ne 2 -or $marker[0] -cne $slotDigest -or
        $marker[1] -cne 'slot-v007-gameplay-protocol=0x3A') { throw 'Install the exact Slots v007 runtime first.' }
    $slotPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($slot in $slots) {
        if ($slot.path -cnotmatch '^assets/(models/slots-v007-dynamic/[a-z0-9-]+\.glb|textures/(slot-v007-|wh-slot-v007-)[a-z0-9-]+\.png)$' -or
            !$slotPaths.Add($slot.path)) { throw 'Unexpected slot manifest path.' }
        $file = Get-Item -LiteralPath (Join-Path $release $slot.path)
        if ($file.LinkType -or $file.Length -ne $slot.bytes -or
            (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $slot.sha256) {
            throw "Slot package asset differs from the verified catalogue: $($slot.path)"
        }
    }
    $playtestRuntimeNames += @($slots | ForEach-Object { $_.path }) + @($slotMarker)
    $required += @($slots | ForEach-Object { $_.path.Replace('/','\') }) + @($slotMarker.Replace('/','\'))
}
# Three optional decision-wayfinding plaques, independently reviewed on both
# current released lower shell and the separate v006 visual-finish candidate.
if ($IncludeDecisionPlaquesV001) {
    $plaqueManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'DecisionPlaquesV001Manifest.json') -Raw | ConvertFrom-Json
    $plaques = @($plaqueManifest.required_assets)
    $plaqueShell = $plaqueManifest.required_shell
    if ($plaques.Count -ne 6 -or $plaqueShell.path -cne 'assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb' -or @($plaqueShell.accepted).Count -ne 2) { throw 'Unexpected decision plaque manifest.' }
    $plaquePaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if ($Poker2WallRepairV001) {
        if (@($plaqueShell.accepted | Where-Object { $_.bytes -eq $poker2Repair.prior.bytes -and $_.sha256 -ceq $poker2Repair.prior.sha256 }).Count -ne 1) { throw 'Decision plaque prior shell pin mismatch.' }
        $plaqueShell.accepted = @($plaqueShell.accepted) + @($poker2Repair.candidate)
        if ($CombinedInteriorV011) { $plaqueShell.accepted += @($combinedRows | Where-Object { $_.path -ceq $plaqueShell.path } | ForEach-Object { $_.candidate }) }
    }
    foreach ($asset in $plaques) {
        if ($asset.path -cnotmatch '^assets/(models/decision-wayfinding/wh-decision-plaque-(west|east|south)-v001-caldera\.glb|textures/wh-decision-plaque-(west|east|south)-v001\.png)$' -or !$plaquePaths.Add($asset.path)) { throw 'Unknown decision plaque path.' }
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.LinkType -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Plaque file differs: $($asset.path)" }
    }
    $plaqueShellFile = Get-Item -LiteralPath (Join-Path $release $plaqueShell.path)
    $plaqueShellDigest = (Get-FileHash -LiteralPath $plaqueShellFile.FullName).Hash.ToLowerInvariant()
    if ($plaqueShellFile.LinkType -or @($plaqueShell.accepted | Where-Object { $_.bytes -eq $plaqueShellFile.Length -and $_.sha256 -ceq $plaqueShellDigest }).Count -ne 1) { throw 'Decision plaque lower shell differs from audited layouts.' }
    if (!([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains('DecisionPlaquesV001 three mounted.'))) { throw 'Build matching plaque source before packaging.' }
    $playtestRuntimeNames += @($plaques | ForEach-Object { $_.path })
    $required += @($plaques | ForEach-Object { $_.path.Replace('/','\') })
}
$selectorBinary = Test-RouletteSelectorBinary (Join-Path $release 'Poker3D.exe')
if ($selectorBinary -ne [bool]$RouletteSelector) {throw 'Roulette selector feature binary requires explicit -RouletteSelector (and vice versa).'}
$selectorRows=@(); $selectorNames=@()
if ($RouletteSelector) {
    $selectorRows=@(Get-RouletteSelectorRuntimeManifest)
    Assert-RouletteSelectorRuntimeFiles $release $selectorRows
    $selectorNames=@($selectorRows | ForEach-Object {$_.path})
    $required += @($selectorNames | ForEach-Object {$_.Replace('/','\')})
}
function Test-PackageRuntimeAsset([string]$Relative) {
    return (Test-PlaytestRuntimeAsset $Relative) -or ($selectorNames -ccontains $Relative.Replace('\','/'))
}
# Dedicated HUD atlas must match the reviewed public-derived RGB/alpha asset.
$hudCardManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'PokerHudCardAtlas.json') -Raw | ConvertFrom-Json
$hudCardAsset = Join-Path $release $hudCardManifest.output
if ((Get-FileHash -LiteralPath $hudCardAsset -Algorithm SHA256).Hash -ne $hudCardManifest.outputSha256) {
    throw 'HUD card atlas missing or differs from reviewed opaque-face derivative.'
}
$worldCardAsset = Join-Path $release $hudCardManifest.source
if ((Get-FileHash -LiteralPath $worldCardAsset -Algorithm SHA256).Hash -ne $hudCardManifest.sourceSha256) {
    throw 'World card atlas changed; preserve its matte/specular mask.'
}

if ($IncludeCardDecksV004) {
    $cardManifest = Join-Path $PSScriptRoot 'CardDecksV004RuntimeAssets.json'
    if ((Get-FileHash -LiteralPath $cardManifest -Algorithm SHA256).Hash.ToLowerInvariant() -cne 'c5ad8e4b3a3f74929e0535ed956449c4796f7e01de950eb6f67961d50cf97a98') {
        throw 'Cards v004 manifest differs from the approved catalogue.'
    }
    $cardAssets = @(Get-Content -LiteralPath $cardManifest -Raw | ConvertFrom-Json)
    $cardPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if ($cardAssets.Count -ne 48) { throw 'Cards v004 requires all twelve complete deck families.' }
    foreach ($asset in $cardAssets) {
        if ($asset.path -cnotmatch '^assets/textures/card-decks-v004/(A-classic|B-deco|C-jumbo|D-jumbo-deco|E-casino-red|F-casino-blue|G-reserve-navy|H-reserve-burgundy|I-club-forest|J-club-charcoal|K-imperial-black|L-royal-violet)/poker3d-(holdem-atlas|card-back|card-ace-heart|card-ace-spade)\.png$' -or
            !$cardPaths.Add($asset.path)) { throw 'Unexpected Cards v004 manifest path.' }
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            $file.Length -ne $asset.bytes -or
            (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) {
            throw "Cards v004 runtime differs: $($asset.path)"
        }
    }
    $exeText = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe')))
    if (!$exeText.Contains('CardDecksV004 presentation ready.')) { throw 'Build matching Cards v004 source before packaging.' }
    $playtestRuntimeNames += @($cardAssets | ForEach-Object { $_.path })
    $required += @($cardAssets | ForEach-Object { $_.path.Replace('/','\') })
}

if ($IncludeChipLooksV003High) {
    . (Join-Path $PSScriptRoot 'Verify-HighChipArt.ps1')
    $highChipArt = @(Get-VerifiedHighChipArt (Join-Path $PSScriptRoot 'ChipLooksV003HighRuntimeAssets.json') $release)
    $playtestRuntimeNames += @($highChipArt | ForEach-Object { $_.path })
    $required += @($highChipArt | ForEach-Object { $_.path.Replace('/','\') })
}
# Map v004 runtime art is explicit and exact, never silently omitted or
# included in a baseline ZIP. No broad texture wildcard.
if ($MapV004) {
    $mapExpected = @(
        'assets/textures/hud-map-ground-v004.png'
        'assets/textures/hud-map-reserve-v004.png'
        'assets/textures/hud-map-exterior-v004.png'
        'assets/textures/hud-map-plaza-v004.png'
        'assets/textures/hud-map-marker-v004.png'
        'assets/textures/hud-map-ground-slots-v004.png'
        'assets/textures/hud-map-reserve-slots-v004.png'
    )
    $mapManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'map-v004/RuntimeAssets.json') -Raw | ConvertFrom-Json
    $mapAssets = @($mapManifest.required_assets.PSObject.Properties)
    $mapSeen = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    if ($mapAssets.Count -ne $mapExpected.Count) { throw 'Map v004 manifest must contain exactly seven PNGs.' }
    $mapExe = Join-Path $release 'Poker3D.exe'
    if (-not ([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($mapExe)).Contains('POKER3D_MAP_V004'))) {
        throw 'Map v004 requires a matching source-built sprite-enabled Poker3D executable.'
    }
    foreach ($asset in $mapAssets) {
        if ($mapExpected -cnotcontains $asset.Name -or !$mapSeen.Add($asset.Name) -or $asset.Value -cnotmatch '^[a-f0-9]{64}$') {
            throw "Unexpected map manifest path or hash: $($asset.Name)"
        }
        $file = Get-Item -LiteralPath (Join-Path $release $asset.Name)
        if ($file.PSIsContainer -or $file.LinkType -or
            (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.Value) {
            throw "Map v004 runtime asset differs: $($asset.Name)"
        }
    }
    $playtestRuntimeNames += $mapExpected
    $required += @($mapExpected | ForEach-Object { $_.Replace('/','\') })
}

# Dedicated HUD atlas must match the reviewed public-derived RGB/alpha asset.
$hudCardManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'PokerHudCardAtlas.json') -Raw | ConvertFrom-Json
$hudCardAsset = Join-Path $release $hudCardManifest.output
if ((Get-FileHash -LiteralPath $hudCardAsset -Algorithm SHA256).Hash -ne $hudCardManifest.outputSha256) {
    throw 'HUD card atlas missing or differs from reviewed opaque-face derivative.'
}
$worldCardAsset = Join-Path $release $hudCardManifest.source
if ((Get-FileHash -LiteralPath $worldCardAsset -Algorithm SHA256).Hash -ne $hudCardManifest.sourceSha256) {
    throw 'World card atlas changed; preserve its matte/specular mask.'
}

$reserveMarker = 'POKER3D_RESERVE_CASHIER_V009'
$reserveBinary = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($reserveMarker)
if (!$ReserveCashierV008 -or !$reserveBinary) { throw 'This branch requires the Reserve cashier v009 fixed leaf feature binary and explicit -ReserveCashierV008.' }
$reserveRows = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'ReserveCashierV008Runtime.json') -Raw | ConvertFrom-Json)
if ($reserveRows.Count -ne 49 -or @($reserveRows.path | Sort-Object -Unique).Count -ne 49) { throw 'Invalid Reserve cashier manifest' }
foreach ($row in $reserveRows) {
    if ($row.path -cnotmatch '^assets/(models/reserve-cashier-upstairs-v009/[a-zA-Z0-9-]+\.glb|textures/[a-z0-9-]+\.png)$') { throw 'Unexpected Reserve cashier path' }
    $file = Get-Item -LiteralPath (Join-Path $release $row.path)
    if ($file.LinkType -or $file.Length -ne $row.bytes -or (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $row.sha256) { throw "Reserve cashier asset mismatch: $($row.path)" }
}
$required += @($reserveRows | ForEach-Object { $_.path.Replace('/','\') })
$playtestRuntimeNames += @($reserveRows.path)

# Optional wall decor v002: only the exact verified assets and all three shells.
# Baseline ZIPs do not include these new paths.
if ($IncludeArchitecturalDecorV002) {
    $decorManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'ArchitecturalDecorV002Manifest.json') -Raw | ConvertFrom-Json
    $decor = @($decorManifest.required_assets)
    $decorShells = @($decorManifest.required_shells)
    Use-Poker2ReviewedShellPin $decorShells
    Use-CombinedInteriorPin $decorShells
    if ($decor.Count -ne 10 -or $decorShells.Count -ne 3) { throw 'Unexpected architectural decor manifest.' }
    $decorPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($asset in $decor) {
        if ($asset.path -cnotmatch '^assets/(models/decor-v002/WH-decor-v002-(gallery-fluted-fan|gallery-garnet-cartouche|reserve-fan-insert)-caldera\.glb|textures/wh-decor-v002-[a-f0-9]{20}\.png)$' -or !$decorPaths.Add($asset.path)) { throw 'Unexpected decor path.' }
    }
    foreach ($asset in $decorShells) {
        if ($asset.path -cnotmatch '^assets/models/white-house-interior/white-house-(lower-shell-bar-niche-v004|upper-west|upper-east)-caldera\.glb$' -or !$decorPaths.Add($asset.path)) { throw 'Unexpected decor shell path.' }
    }
    foreach ($asset in ($decor + $decorShells)) {
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.LinkType -or $file.Length -ne $asset.bytes -or
            (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $asset.sha256) {
            throw "Architectural decor placement depends on exact reviewed bytes: $($asset.path)"
        }
    }
    $exeText = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe')))
    if (!$exeText.Contains('ArchitecturalDecorV002 expanded 21 mounts ready.')) { throw 'Build matching expanded architectural decor source before packaging.' }
    $playtestRuntimeNames += @($decor | ForEach-Object { $_.path })
    $required += @($decor + $decorShells | ForEach-Object { $_.path.Replace('/','\') })
}
# Five approved campaign ads: exactly fifteen new files and existing exact prerequisites.
if ($IncludeCampaignAdsV007) {
    $adManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'CampaignAdsV007Manifest.json') -Raw | ConvertFrom-Json
    $adAssets = @($adManifest.required_assets)
    $adShells = @($adManifest.required_shells)
    Use-Poker2ReviewedShellPin $adShells
    Use-CombinedInteriorPin $adShells
    $adShared = @($adManifest.required_shared_frame_textures)
    if ($adAssets.Count -ne 15 -or $adShells.Count -ne 2 -or $adShared.Count -ne 6) { throw 'Unexpected campaign ads v007 manifest.' }
    $adPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($asset in $adAssets) {
        if ($asset.path -cnotmatch '^assets/(models/advertisements-v007/WH-advertisement-campaign-(hoodford-reserve|mack-praniels|monkey-drank|northern-uncomfortability|pitos)-v007-caldera\.glb|textures/wh-ad-campaign-v007-(hoodford-reserve|mack-praniels|monkey-drank|northern-uncomfortability|pitos)-(art|plaque)-spec\.png)$' -or !$adPaths.Add($asset.path)) { throw 'Unexpected campaign ad asset path.' }
    }
    foreach ($asset in $adShells) {
        if ($asset.path -cnotmatch '^assets/models/white-house-interior/white-house-(lower-shell-bar-niche-v004|upper-west)-caldera\.glb$' -or !$adPaths.Add($asset.path)) { throw 'Unexpected campaign ad shell path.' }
    }
    foreach ($asset in $adShared) {
        if ($asset.path -cnotmatch '^assets/textures/wh-advertisement-v005-[a-f0-9]{20}\.png$' -or !$adPaths.Add($asset.path)) { throw 'Unexpected campaign ad shared texture path.' }
    }
    foreach ($asset in ($adAssets + $adShells + $adShared)) {
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) {
            throw "Campaign ad requires exact verified runtime bytes: $($asset.path)"
        }
    }
    $exeText = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe')))
    if (!$exeText.Contains('CampaignAdsV007 five mounts ready.')) { throw 'Build matching five-campaign ads source before packaging.' }
    $playtestRuntimeNames += @($adAssets | ForEach-Object { $_.path })
    $required += @($adAssets + $adShells + $adShared | ForEach-Object { $_.path.Replace('/','\') })
}

# Current secure service queue source requires all exact reviewed asset modules.
$queueManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'ServiceQueuesV001Runtime.json') -Raw | ConvertFrom-Json
$queueAssets = @($queueManifest.required_assets)
$queueBase = @($queueManifest.required_baseline)
Use-CombinedInteriorPin $queueBase
$queuePaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
if ($queueAssets.Count -ne 82 -or $queueBase.Count -ne 5) { throw 'Unexpected service queue manifest.' }
foreach ($asset in ($queueAssets + $queueBase)) {
    if ($asset.path -cnotmatch '^assets/(models|textures)/[a-zA-Z0-9_./-]+$' -or $asset.path -match '(^|/)\.{1,2}(/|$)' -or !$queuePaths.Add($asset.path)) { throw 'Unexpected queue asset path.' }
    $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Service queue requires exact reviewed asset: $($asset.path)" }
}
if (!$InventoryOnly -and !([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($queueManifest.marker))) { throw 'Build matching secure queue source before packaging.' }
$playtestRuntimeNames += @($queueAssets | ForEach-Object { $_.path })
$required += @($queueAssets + $queueBase | ForEach-Object { $_.path.Replace('/','\') })

# Physical BROKE? LOST? clipboard requires the same verified #48 cage and its exact two assets.
$recoveryManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RecoveryClipboardV002Runtime.json') -Raw | ConvertFrom-Json
$recoveryAssets = @($recoveryManifest.required_assets)
$recoveryPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
if ($recoveryAssets.Count -ne 2) { throw 'Unexpected recovery clipboard manifest.' }
foreach ($asset in $recoveryAssets) {
    if ($asset.path -cnotmatch '^assets/(models|textures)/[a-zA-Z0-9_./-]+$' -or $asset.path -match '(^|/)\.{1,2}(/|$)' -or !$recoveryPaths.Add($asset.path)) { throw 'Unexpected recovery clipboard path.' }
    $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Recovery clipboard requires exact reviewed asset: $($asset.path)" }
}
if (!$InventoryOnly -and !([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($recoveryManifest.marker))) { throw 'Build matching recovery clipboard source before packaging.' }
$playtestRuntimeNames += @($recoveryAssets | ForEach-Object { $_.path })
$required += @($recoveryAssets | ForEach-Object { $_.path.Replace('/','\') })


# Separate approved display-only overlay, depends on exact secure queue runtime.
if ($IncludePrizeStaticDisplayV001) {
    $displayManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'PrizeStaticDisplayV001Runtime.json') -Raw | ConvertFrom-Json
    $displayAssets = @($displayManifest.required_assets)
    $displayBase = @($displayManifest.required_baseline)
    Use-CombinedInteriorPin $displayBase
    $displayPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if ($displayAssets.Count -ne 54 -or $displayBase.Count -ne 2) { throw 'Invalid visual stock display manifest.' }
    foreach ($asset in ($displayAssets + $displayBase)) {
        if ($asset.path -cnotmatch '^assets/(models|textures)/[a-zA-Z0-9_./-]+$' -or $asset.path -match '(^|/)\.{1,2}(/|$)' -or !$displayPaths.Add($asset.path)) { throw 'Unexpected static display path.' }
        $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
        if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Static stock display exact asset mismatch: $($asset.path)" }
    }
    if (!$InventoryOnly -and !([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($displayManifest.marker))) { throw 'Build matching display-only source before packaging.' }
    $playtestRuntimeNames += @($displayAssets | ForEach-Object { $_.path })
    $required += @($displayAssets + $displayBase | ForEach-Object { $_.path.Replace('/','\') })
}
if ($IncludePinballV006) {
    $pinballManifest = Join-Path $PSScriptRoot 'PinballMidnightV006Assets.json'
    $pinballDigest = 'df6a8fe324c49fe96983711e915c76f1892f55b21ab86730af86a942644ce94f'
    if ((Get-FileHash -LiteralPath $pinballManifest).Hash.ToLowerInvariant() -cne $pinballDigest) { throw 'Pinball catalogue digest mismatch.' }
    $pinballMarker = 'assets/models/pinball-midnight-express-v006/runtime-installed.sha256'
    if ((Get-Content -LiteralPath (Join-Path $release $pinballMarker) -Raw).Trim() -cne $pinballDigest) { throw 'Install exact pinball runtime first.' }
    $exeText = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe')))
    if (!$exeText.Contains('POKER3D_PINBALL_MIDNIGHT_V006') -or !$exeText.Contains('assets/models/pinball-midnight-express-v006-baked')) { throw 'Build matching Pinball source first.' }
    $pinballRows = @(Get-Content -LiteralPath $pinballManifest -Raw | ConvertFrom-Json)
    if ($pinballRows.Count -ne 80 -or @($pinballRows.path | Sort-Object -Unique).Count -ne 80) { throw 'Pinball catalogue invalid.' }
    foreach ($row in $pinballRows) {
        if ($row.path -cnotmatch '^assets/(models/pinball-midnight-express-v006/[a-z0-9-]+\.glb|textures/wh-pinball-v006-[a-z0-9-]+\.png)$') { throw 'Unexpected pinball path.' }
        $file = Get-Item -LiteralPath (Join-Path $release $row.path)
        if ($file.LinkType -or $file.Length -ne $row.bytes -or (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $row.sha256) { throw "Pinball runtime mismatch: $($row.path)" }
    }
    $pinballBakeManifest = Join-Path $PSScriptRoot 'PinballMidnightV006BakedAssets.json'
    if ((Get-FileHash -LiteralPath $pinballBakeManifest).Hash.ToLowerInvariant() -cne 'f6c65c254e35061709ecd91360c39eaf03deeb248c0536f86f7f6d5ae4aec3ce') { throw 'Pinball compatibility catalogue digest mismatch.' }
    $pinballBakeRows = @(Get-Content -LiteralPath $pinballBakeManifest -Raw | ConvertFrom-Json)
    if ($pinballBakeRows.Count -ne 46 -or @($pinballBakeRows.path | Sort-Object -Unique).Count -ne 46) { throw 'Pinball compatibility catalogue invalid.' }
    foreach ($row in $pinballBakeRows) {
        if ($row.path -cnotmatch '^assets/models/pinball-midnight-express-v006-baked/[a-z0-9-]+\.glb$') { throw 'Unexpected pinball compatibility path.' }
        $file = Get-Item -LiteralPath (Join-Path $release $row.path)
        if ($file.LinkType -or $file.Length -ne $row.bytes -or (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $row.sha256) { throw "Pinball compatibility mismatch: $($row.path)" }
    }
    $pinballRows += $pinballBakeRows
    $playtestRuntimeNames += @($pinballRows.path) + @($pinballMarker)
    $required += @($pinballRows | ForEach-Object { $_.path.Replace('/','\') }) + @($pinballMarker.Replace('/','\')) + @('Start-Pinball-Solo.cmd')
}
if ($IncludeBubbleSoloV007) {
    $manifest = Join-Path $PSScriptRoot 'BubbleSoloV007Manifest.json'
    if ((Get-FileHash -LiteralPath $manifest).Hash.ToLowerInvariant() -cne 'e44a36dd34ba7cf7f5d4963462c29e17b03d369d3c50166571808838a7462959') {
        throw 'Bubble solo manifest digest mismatch.'
    }
    $binary = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe')))
    if (!$binary.Contains('--bubble-craps-solo') -or !$binary.Contains('wh-bubble-v007-live-glyphs.png')) { throw 'Bubble solo feature binary required.' }
    $bubbleRows = @((Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).required_files)
    if ($bubbleRows.Count -ne 29 -or @($bubbleRows.path | Sort-Object -Unique).Count -ne 29) { throw 'Invalid Bubble solo catalogue.' }
    foreach ($row in $bubbleRows) {
        if ($row.path -cnotmatch '^assets/(models/bubble-communal-v005/wh-bubble-[a-z0-9-]+\.glb|textures/wh-bubble-[a-z0-9-]+\.png)$') { throw "Unexpected Bubble asset: $($row.path)" }
        $item = Get-Item -LiteralPath (Join-Path $release $row.path)
        if ($item.LinkType -or $item.Length -ne $row.bytes -or (Get-FileHash -LiteralPath $item.FullName).Hash.ToLowerInvariant() -cne $row.sha256) { throw "Bubble solo asset mismatch: $($row.path)" }
    }
    $playtestRuntimeNames += @($bubbleRows.path)
    $required += @($bubbleRows.path)
}
# Gallery V002: exact original artwork, revised source mounting, optional only.
if ($IncludeGalleryV002) {
    $galleryManifestPath = Join-Path $PSScriptRoot 'CasinoGalleryV001Runtime.json'
    $galleryText = [IO.File]::ReadAllText($galleryManifestPath).Replace("`r`n","`n")
    $galleryHasher = [Security.Cryptography.SHA256]::Create()
    try { $galleryManifestHash = ([BitConverter]::ToString($galleryHasher.ComputeHash([Text.Encoding]::UTF8.GetBytes($galleryText)))).Replace('-','').ToLowerInvariant() }
    finally { $galleryHasher.Dispose() }
    if ($galleryManifestHash -cne 'f6371942bd716d1e585a0753dade8dc70b239d980a4eb358dc80a34169359bb6') { throw 'Gallery exact manifest differs.' }
    $galleryManifest = $galleryText | ConvertFrom-Json
    $galleryAssets = @($galleryManifest.required_assets)
    $galleryBase = @($galleryManifest.required_baseline)
    Use-CombinedInteriorPin $galleryBase
    $galleryPaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if ($galleryAssets.Count -ne 14 -or $galleryBase.Count -ne 1 -or $galleryBase[0].path -cne 'assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb') { throw 'Invalid gallery manifest.' }
    foreach ($asset in $galleryAssets) {
        if ($asset.path -cnotmatch '^assets/(models/gallery-v001/wh-gallery-v001-[a-z0-9-]+-caldera\.glb|textures/wh-gallery-v001-[a-z0-9-]+\.png)$') { throw 'Unexpected gallery asset path.' }
    }
    foreach ($asset in ($galleryAssets + $galleryBase)) {
        if (!$galleryPaths.Add($asset.path)) { throw 'Duplicate gallery asset path.' }
        $leaf = $release
        foreach ($component in $asset.path.Split('/')) {
            $leaf = Join-Path $leaf $component
            $item = Get-Item -LiteralPath $leaf
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Gallery linked asset path: $($asset.path)" }
        }
        $file = Get-Item -LiteralPath $leaf
        if ($file.PSIsContainer -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Gallery exact asset mismatch: $($asset.path)" }
    }
    if (!$InventoryOnly -and !([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($galleryManifest.marker))) { throw 'Build matching visual gallery V002 source before packaging.' }
    $playtestRuntimeNames += @($galleryAssets | ForEach-Object { $_.path })
    $required += @($galleryAssets + $galleryBase | ForEach-Object { $_.path.Replace('/','\') })
}
# Opt-in only; current private source does not implement the live machine renderer.
if ($IncludeBubbleMultiV003) {
    if (!$IncludeBubbleSoloV007) { throw 'Bubble multi requires the existing Bubble model and protocol.' }
    $manifest = Join-Path $PSScriptRoot 'BubbleMultiV003Manifest.json'
    if ((Get-FileHash -LiteralPath $manifest).Hash.ToLowerInvariant() -cne 'deb5c937489a342195924494376ecedbea4e5a32254a327cbe818db018f8a7c8') { throw 'Bubble multi manifest digest mismatch.' }
    if (!$binary.Contains('POKER3D_BUBBLE_MULTI_V003_RUNTIME')) { throw 'Matching live Bubble multi executable required; isolated presentation contract not deployable.' }
    $catalog = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
    $multiRows = @($catalog.required_files) + @($catalog.required_baseline)
    if ($catalog.required_files.Count -ne 56 -or $catalog.required_baseline.Count -ne 1 -or @($multiRows.path | Sort-Object -Unique).Count -ne 57) { throw 'Invalid Bubble multi catalogue.' }
    foreach ($row in $multiRows) {
        if ($row.path -cnotmatch '^assets/(models/bubble-multi-v001/wh-bubble-[a-z0-9-]+\.glb|textures/wh-bubble-[a-z0-9-]+\.png)$') { throw "Unexpected Bubble multi asset: $($row.path)" }
        $item = Get-Item -LiteralPath (Join-Path $release $row.path)
        $parent = $item.Directory
        while ($parent) {
            if ($parent.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Linked Bubble multi asset parent: $($row.path)" }
            $parent = $parent.Parent
        }
        if ($item.LinkType -or $item.Length -ne $row.bytes -or (Get-FileHash -LiteralPath $item.FullName).Hash.ToLowerInvariant() -cne $row.sha256) { throw "Bubble multi asset mismatch: $($row.path)" }
    }
    $playtestRuntimeNames += @($catalog.required_files.path)
    $required += @($catalog.required_files.path)
}
$assetRoot = (Resolve-Path -LiteralPath (Join-Path $release 'assets')).Path.TrimEnd('\')
$runtimeFiles = @(Get-ChildItem -LiteralPath $assetRoot -Recurse -File | ForEach-Object {
    $relative = 'assets/' + $_.FullName.Substring($assetRoot.Length+1).Replace('\','/')
    if ((Test-PackageRuntimeAsset $relative) -and ($bplus.replaced_runtime_paths -cnotcontains $relative)) {
        [pscustomobject]@{ Source = $_.FullName; Relative = $relative }
    }
})
# West Reserve actual wall return and original matching service unit.
$westReserve = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'ReserveMiniBarV001Runtime.json') -Raw | ConvertFrom-Json
$westReserveRows = @($westReserve.required_assets) + @($westReserve.required_baseline)
Use-CombinedInteriorPin $westReserveRows
if (@($westReserve.required_assets).Count -ne 2 -or @($westReserve.required_baseline).Count -ne 19) { throw 'Invalid West Reserve miniature bar/return manifest.' }
$westReservePaths=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($asset in $westReserveRows) {
    if ($asset.path -cnotmatch '^assets/(models|textures)/[a-zA-Z0-9_./-]+$' -or $asset.path -match '(^|/)\.{1,2}(/|$)' -or !$westReservePaths.Add($asset.path)) { throw 'Unexpected West Reserve path.' }
    $file=Get-Item -LiteralPath (Join-Path $release $asset.path)
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "West Reserve exact asset differs: $($asset.path)" }
}
if (!$InventoryOnly -and !([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($westReserve.marker))) { throw 'Build matching Reserve bar/return source before packaging.' }
$required += @($westReserveRows | ForEach-Object { $_.path.Replace('/','\') })
# East portal inherits exactly six original texture files, west wing and balcony deck.
$eastPortal = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'EastReservePortalV001Runtime.json') -Raw | ConvertFrom-Json
$eastPortalPins = @($eastPortal.required_baseline)
Use-CombinedInteriorPin $eastPortalPins
if ($eastPortalPins.Count -ne 8) { throw 'Invalid East portal dependency manifest.' }
foreach ($asset in $eastPortalPins) {
    $file = Get-Item -LiteralPath (Join-Path $release $asset.path)
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -ne $asset.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "East portal inherited dependency differs: $($asset.path)" }
}
$required += @($eastPortalPins | ForEach-Object { $_.path.Replace('/','\') })
# Physical floor and shared movement bake must be the matching release pair.
$portalSeam = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UpperPortalSeamRuntimeAssets.json') -Raw | ConvertFrom-Json
$portalSeamFiles = @($portalSeam.required_assets.PSObject.Properties)
if ($CombinedInteriorV011) {
    foreach ($asset in $portalSeamFiles) {
        $row = @($combinedRows | Where-Object { $_.path -ceq $asset.Name })
        if ($row.Count -ne 1 -or $asset.Value.sha256 -cne $row[0].prior.sha256 -or $asset.Value.bytes -ne $row[0].prior.bytes) { throw 'Combined wing historical pin mismatch.' }
        $asset.Value.bytes = $row[0].candidate.bytes
        $asset.Value.sha256 = $row[0].candidate.sha256
    }
}
if ($portalSeamFiles.Count -ne 2) { throw 'Invalid physical portal seam contract.' }
if (!$InventoryOnly) {
    if (-not ([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $release 'Poker3D.exe'))).Contains($portalSeam.marker))) {
        throw 'Package requires the matching physical portal seam executable.'
    }
    foreach ($asset in $portalSeamFiles) {
        $entry = @($runtimeFiles | Where-Object { $_.Relative -ceq $asset.Name })
        if ($entry.Count -ne 1) { throw "Physical portal seam asset missing or duplicate: $($asset.Name)" }
        $file = Get-Item -LiteralPath $entry[0].Source
        if ($file.LinkType -or $file.Length -ne $asset.Value.bytes -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.Value.sha256) {
            throw "Physical portal seam asset differs from authoritative bake: $($asset.Name)"
        }
    }
}
$runtimeDlls = @('assimp-vc143-mt.dll','glfw3.dll','kubazip.dll','minizip.dll','poly2tri.dll',
                 'pugixml.dll','vulkan-1.dll','zlib1.dll')
foreach ($name in $runtimeDlls) {
    if (!(Test-Path -LiteralPath (Join-Path $release $name) -PathType Leaf)) {
        throw "Required runtime DLL missing: $name"
    }
}
$required = @($required) + @($runtimeDlls)
foreach ($item in $required | Where-Object { $_ -like 'assets\*' }) {
    if (!(Test-PackageRuntimeAsset $item)) { throw "Asset policy excluded required file: $item" }
}
if ($PrivateJukeboxWav) {
    if (!$TitleMenu -or $InventoryOnly) { throw 'Supplied track is only for this private title-menu test archive' }
    $track = Get-Item -LiteralPath $PrivateJukeboxWav
    if ($track.Name -cne 'crackmas-tree.wav' -or $track.Length -ne 18542158 -or
        $track.PSIsContainer -or ($track.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'Supplied local track is not the expected authorized WAV'
    }
    $required += @('jukebox\crackmas-tree.wav', 'Start-PrivatePlaytest.cmd')
}
if ($InventoryOnly) {
    # This branch reports names only and cannot stage, zip, launch, or start Steam.
    $runtimeFiles.Relative | Sort-Object
    return
}

# Obtain only this build's third-party notices and official app-local CRT.
$cachePath = Join-Path (Split-Path -Parent $release) 'CMakeCache.txt'
$cache = @{}
if (Test-Path -LiteralPath $cachePath) {
    foreach ($line in Get-Content -LiteralPath $cachePath) {
        if ($line -match '^([^#/][^:]*):[^=]*=(.*)$') { $cache[$Matches[1]] = $Matches[2] }
    }
}
$stageRoot = [IO.Path]::GetFullPath((Join-Path $repo 'out\dist\.staging'))
$stage = Join-Path $stageRoot ([guid]::NewGuid().ToString('N'))
$unpacked = Join-Path $stage 'Poker3D'
New-Item -ItemType Directory -Path $unpacked -Force | Out-Null
New-Item -ItemType Directory -Path (Split-Path -Parent $archive) -Force | Out-Null
$stageFull = (Resolve-Path -LiteralPath $stage).Path
function Copy-RuntimeFile([string] $Source, [string] $Relative) {
    $file = Get-Item -LiteralPath $Source
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Package source must be a regular file: $Source"
    }
    $destination = [IO.Path]::GetFullPath((Join-Path $unpacked $Relative))
    if (!$destination.StartsWith($unpacked+'\',[StringComparison]::OrdinalIgnoreCase)) {
        throw "Package path escapes staging directory: $Relative"
    }
    New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
    Copy-Item -LiteralPath $Source -Destination $destination
}
try {
    Copy-RuntimeFile (Join-Path $release 'Poker3D.exe') 'Poker3D.exe'
    if ($IncludePinballV006) { Copy-RuntimeFile (Join-Path $PSScriptRoot 'Start-Pinball-Solo.cmd') 'Start-Pinball-Solo.cmd' }
    if ($PrivateJukeboxWav) {
        Copy-RuntimeFile $track.FullName 'jukebox\crackmas-tree.wav'
        Copy-RuntimeFile (Join-Path $PSScriptRoot 'Start-PrivatePlaytest.cmd') 'Start-PrivatePlaytest.cmd'
    }
    # Fresh known-safe config, not a potentially modified local developer config.
    @'
[logging]
enabled = true
directory = "logs"
console = true
level = "info"

[vulkan]
validation_layers = false
'@ | Set-Content -LiteralPath (Join-Path $unpacked 'caldera.toml') -Encoding ASCII
    foreach ($name in $runtimeDlls) {
        Copy-RuntimeFile (Join-Path $release $name) $name
    }
    if (!$OfflinePreview) {
        Copy-RuntimeFile $steamDllPath 'steam_api64.dll'
        Copy-RuntimeFile $steamIdPath 'steam_appid.txt'
    }
    foreach ($file in $runtimeFiles) { Copy-RuntimeFile $file.Source $file.Relative }
    if (@($runtimeFiles | Where-Object { $_.Relative -like 'assets/audio/*' }).Count) {
        Copy-RuntimeFile (Join-Path $repo 'AUDIO-SOURCES.md') 'licenses/AUDIO-SOURCES.md'
        if (@($runtimeFiles | Where-Object { $_.Relative -match '^assets/audio/(roulette-wheel-roll|chip-contact)-recorded-' }).Count) {
            Copy-RuntimeFile (Join-Path $repo 'licenses/recorded-table-foley-manifest.json') 'licenses/recorded-table-foley-manifest.json'
        }
        if (@($runtimeFiles | Where-Object { $_.Relative -like 'assets/audio/roulette-wheel-roll-recorded-*.wav' }).Count) {
            Copy-RuntimeFile (Join-Path $repo 'licenses/roulette-roll-labyrinth-MIT.txt') 'licenses/roulette-roll-labyrinth-MIT.txt'
        }
        if (@($runtimeFiles | Where-Object { $_.Relative -eq 'assets/audio/duck-squeak.wav' }).Count) {
            Copy-RuntimeFile (Join-Path $repo 'assets/audio/duck-squeak-source.txt') 'licenses/duck-squeak-source.txt'
        }
    }

    Copy-RuntimeFile (Join-Path $repo 'LICENSE') 'LICENSE.txt'
    if ($TitleMenu) {
        Copy-RuntimeFile (Join-Path $PSScriptRoot 'PlaytestTitleInstructions.txt') 'START_HERE.txt'
    } elseif (!$OfflinePreview) {
        Copy-RuntimeFile (Join-Path $PSScriptRoot 'PlaytestHost.cmd') 'Host.cmd'
        Copy-RuntimeFile (Join-Path $PSScriptRoot 'PlaytestJoin.cmd') 'Join.cmd'
        Copy-RuntimeFile (Join-Path $PSScriptRoot 'PlaytestInstructions.txt') 'START_HERE.txt'
    } else {
        'Local packaging verification only, NOT a multiplayer build. Extract the whole folder, then double-click Poker3D.exe.' |
            Set-Content -LiteralPath (Join-Path $unpacked 'START_HERE.txt') -Encoding ASCII
    }
    if ($IncludePinballV006) {
        @(
            '',
            'OPTIONAL SOLO PINBALL AND CRAPS',
            'Close this game before launching Start-Pinball-Solo.cmd.',
            'This opens a separate OFFLINE casino session, not a Steam room.',
            'In the Grand Hall, face one of the four Midnight Express cabinets and press E.',
            'Hold/release Space to launch; Left/Right Shift flip; E or Esc leaves.',
            'R restarts after three balls. Free play, score only, no wagers or rewards.',
            'Traditional Craps is also playable in the East South room in this solo session.',
            'Traditional Craps remains solo-only. For multiplayer Pinball, use the regular Steam launcher.',
            'Four separate Midnight Express cabinets: E joins that cabinet''s five-second roster (1-4 players).',
            'Each player gets one ball per pass, for three passes. Follow the on-screen turn order.'
        ) | Add-Content -LiteralPath (Join-Path $unpacked 'START_HERE.txt') -Encoding ASCII
    }

    if ($IncludeBubbleSoloV007) {
        @(
            '',
            'MULTIPLAYER BUBBLE CRAPS',
            'Join any open station in the Steam room. Dice and timer are shared.',
            'Your bets and returns are private. Walking away does not cancel them.',
            'Find the machine in the east casino rooms. Face a station and press E.',
            'Roll with Enter when prompted, R shows rules, E or Esc leaves.'
        ) | Add-Content -LiteralPath (Join-Path $unpacked 'START_HERE.txt') -Encoding ASCII
    }

    $share = $VcpkgShare
    if (!$share -and $cache.ContainsKey('VCPKG_INSTALLED_DIR') -and $cache.ContainsKey('VCPKG_TARGET_TRIPLET')) {
        $share = Join-Path (Join-Path $cache['VCPKG_INSTALLED_DIR'] $cache['VCPKG_TARGET_TRIPLET']) 'share'
    }
    if ($share) {
        if (!(Test-Path -LiteralPath $share -PathType Container)) { throw 'Dependency license folder not found.' }
        if (Test-Path -LiteralPath $share) {
            foreach ($package in Get-ChildItem -LiteralPath $share -Directory) {
                $notice = Join-Path $package.FullName 'copyright'
                if (Test-Path -LiteralPath $notice -PathType Leaf) {
                    Copy-RuntimeFile $notice ("licenses\"+$package.Name+'.txt')
                }
            }
        }
    }
    $crt = $null
    $vs = $VisualStudioRoot
    if (!$vs -and $cache.ContainsKey('CMAKE_GENERATOR_INSTANCE')) { $vs=$cache['CMAKE_GENERATOR_INSTANCE'] }
    if ($vs) {
        $redistRoot = Join-Path $vs 'VC\Redist\MSVC'
        if (Test-Path -LiteralPath $redistRoot) {
            $crt = Get-ChildItem -LiteralPath $redistRoot -Directory |
                Where-Object Name -match '^\d+\.' | Sort-Object { [version]$_.Name } -Descending |
                ForEach-Object { Join-Path $_.FullName 'x64\Microsoft.VC143.CRT' } |
                Where-Object { Test-Path -LiteralPath $_ -PathType Container } | Select-Object -First 1
        }
    }
    if ($crt) {
        foreach ($dll in Get-ChildItem -LiteralPath $crt -Filter '*.dll' -File) {
            if (!(Test-Path -LiteralPath (Join-Path $unpacked $dll.Name))) {
                Copy-RuntimeFile $dll.FullName $dll.Name
            }
        }
    } else {
        if ($TitleMenu) { throw 'Private title-menu ZIP requires the official app-local VC++ CRT. Set -VisualStudioRoot.' }
        Write-Warning 'No official app-local VC++ CRT found; recipients may need the Microsoft x64 Visual C++ Redistributable.'
    }
    if ($TitleMenu -and !(Test-Path -LiteralPath (Join-Path $unpacked 'licenses\assimp.txt') -PathType Leaf)) {
        throw 'Private title-menu ZIP requires dependency notices. Set -VcpkgShare.'
    }

    # Bounded local smoke: must never initiate a multiplayer session.
    if (!$SkipRuntimeCheck -and !$TitleMenu) {
        $stdout = Join-Path $stage 'smoke.log'
        $stderr = Join-Path $stage 'smoke.err'
        $launch = @{
            FilePath = Join-Path $unpacked 'Poker3D.exe'; ArgumentList = @('--frames','30')
            WindowStyle = 'Hidden'; WorkingDirectory = $unpacked
            RedirectStandardOutput = $stdout; RedirectStandardError = $stderr; PassThru = $true
        }
        $p = Start-Process @launch
        if (!$p.WaitForExit(30000)) {
            $p.Kill(); $p.WaitForExit()
            throw 'Packaged runtime smoke test timed out after 30 seconds.'
        }
        $log = Get-Content -LiteralPath $stdout -Raw
        if ($p.ExitCode -ne 0 -or $log -notmatch 'first draw completed' -or
            $log -notmatch 'completed 30 draw iterations') {
            throw "Packaged runtime smoke failed (exit $($p.ExitCode)). Output: $log"
        }
        $logDir = Join-Path $unpacked 'logs'
        if (Test-Path -LiteralPath $logDir) {
            $resolvedLog = (Resolve-Path -LiteralPath $logDir).Path
            if ($resolvedLog -ne ($unpacked+'\logs')) { throw 'Unexpected smoke log path' }
            Remove-Item -LiteralPath $resolvedLog -Recurse -Force
        }
        'Staged runtime verification passed: 30 draw iterations.'
    }
    Get-ChildItem -LiteralPath $unpacked -Recurse -File | Sort-Object FullName |
        ForEach-Object { '{0}  {1}' -f (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(),
                     $_.FullName.Substring($unpacked.Length+1).Replace('\','/') } |
        Set-Content -LiteralPath (Join-Path $unpacked 'SHA256SUMS.txt') -Encoding ASCII

    $candidateZip = Join-Path $stage "package.zip"
    Compress-Archive -LiteralPath $unpacked -DestinationPath $candidateZip -CompressionLevel Optimal
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::OpenRead($candidateZip)
    try {
        $entries = @($zip.Entries | Where-Object { $_.Name } | ForEach-Object { $_.FullName.Replace('\','/') })
        foreach ($file in $required) {
            if ($entries -notcontains ('Poker3D/'+$file.Replace('\','/'))) { throw "ZIP missing required file: $file" }
        }

        if ($IncludeSlotsV007) {
            foreach ($slot in $slots) {
                $name = 'Poker3D/'+$slot.path
                $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $slot.bytes) {
                    throw "Slot ZIP entry missing, misnamed, duplicate or wrong size: $name"
                }
                $stream = $matches[0].Open()
                try {
                    $sha = [Security.Cryptography.SHA256]::Create()
                    try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                    finally { $sha.Dispose() }
                } finally { $stream.Dispose() }
                if ($hash -cne $slot.sha256) { throw "Slot ZIP entry hash mismatch: $name" }
            }
            $name = 'Poker3D/'+$slotMarker
            $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name) { throw 'Slot ZIP marker missing or duplicate.' }
            $reader = [IO.StreamReader]::new($matches[0].Open(),[Text.Encoding]::ASCII)
            try { $archivedMarker = $reader.ReadToEnd() }
            finally { $reader.Dispose() }
            if ($archivedMarker.Replace("`r`n","`n") -cne ($slotDigest+"`nslot-v007-gameplay-protocol=0x3A`n")) { throw 'Slot ZIP marker mismatch.' }
        }

        foreach ($asset in $prizeDetail) {
            $name = 'Poker3D/' + $asset.path
            $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $asset.bytes) {
                throw "Prize detail ZIP entry missing, misnamed or duplicate: $name"
            }
            $stream = $matches[0].Open()
            $hasher = [Security.Cryptography.SHA256]::Create()
            try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
            finally { $stream.Dispose(); $hasher.Dispose() }
            if ($digest -cne $asset.sha256) { throw "Prize detail ZIP entry checksum mismatch: $name" }
        }

        if ($IncludeCardDecksV004) {
            foreach ($asset in $cardAssets) {
                $name = 'Poker3D/' + $asset.path
                $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $asset.bytes) {
                    throw "Cards v004 ZIP entry missing, misnamed or duplicate: $name"
                }
                $stream=$matches[0].Open()
                $hasher=[Security.Cryptography.SHA256]::Create()
                try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
                finally { $stream.Dispose(); $hasher.Dispose() }
                if ($digest -cne $asset.sha256) { throw "Cards v004 ZIP entry checksum mismatch: $name" }
            }
        }

        if ($IncludeChipLooksV003High) {
            foreach ($row in $highChipArt) {
                $entry = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ceq ('Poker3D/'+$row.path) })
                if ($entry.Count -ne 1 -or $entry[0].Length -ne $row.bytes) {
                    throw "High chip ZIP missing, duplicate or wrong size: $($row.path)"
                }
                $stream = $entry[0].Open()
                try {
                    $hasher = [Security.Cryptography.SHA256]::Create()
                    try { $digest = [BitConverter]::ToString($hasher.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                    finally { $hasher.Dispose() }
                    if ($digest -cne $row.sha256) { throw "High chip ZIP hash mismatch: $($row.path)" }
                } finally { $stream.Dispose() }
            }
        }

        if ($IncludeArchitecturalDecorV002) {
            foreach ($asset in ($decor + $decorShells)) {
                $entry = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ceq ('Poker3D/'+$asset.path) })
                if ($entry.Count -ne 1 -or $entry[0].Length -ne $asset.bytes) { throw "Decor ZIP missing or duplicate asset: $($asset.path)" }
                $stream = $entry[0].Open()
                try {
                    $hasher = [Security.Cryptography.SHA256]::Create()
                    try { $digest = [BitConverter]::ToString($hasher.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                    finally { $hasher.Dispose() }
                    if ($digest -cne $asset.sha256) { throw "Decor ZIP bytes differ: $($asset.path)" }
                } finally { $stream.Dispose() }
            }
        }
        if ($IncludeCampaignAdsV007) {
            foreach ($asset in ($adAssets + $adShells + $adShared)) {
                $name = 'Poker3D/' + $asset.path
                $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $asset.bytes) { throw "Ad ZIP missing, misnamed or duplicate: $name" }
                $stream=$matches[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
                try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
                finally { $stream.Dispose(); $hasher.Dispose() }
                if ($digest -cne $asset.sha256) { throw "Campaign ad ZIP checksum mismatch: $name" }
            }
        }

        if ($IncludePrizeStaticDisplayV001) {
            foreach ($asset in ($displayAssets + $displayBase)) {
                $name='Poker3D/'+$asset.path
                $match=@($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name -or $match[0].Length -ne $asset.bytes) { throw "Static display missing, duplicate or misnamed: $name" }
                $stream=$match[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
                try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
                finally { $stream.Dispose(); $hasher.Dispose() }
                if ($digest -cne $asset.sha256) { throw "Static display ZIP hash mismatch: $name" }
            }
        }
        foreach ($asset in ($queueAssets + $queueBase + $recoveryAssets)) {
            $name = 'Poker3D/' + $asset.path
            $match = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name -or $match[0].Length -ne $asset.bytes) { throw "Service/recovery ZIP missing/misnamed/duplicate: $name" }
            $stream=$match[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
            try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
            finally { $stream.Dispose(); $hasher.Dispose() }
            if ($digest -cne $asset.sha256) { throw "Service/recovery ZIP checksum mismatch: $name" }
        }

        foreach ($pin in $guntherPins) {
            $name = 'Poker3D/'+$pin.path
            $match = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name) {
                throw "Gunther ZIP entry missing, differently cased or duplicate: $name"
            }
            $stream = $match[0].Open()
            try {
                if ((Get-FileHash -InputStream $stream -Algorithm SHA256).Hash.ToLowerInvariant() -cne $pin.sha256) {
                    throw "Gunther cache/atlas ZIP hash mismatch: $name"
                }
            } finally { $stream.Dispose() }
        }
        if ($BplusGeometry) {
            foreach ($asset in $bplus.required_assets.PSObject.Properties) {
                $entry = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ceq ('Poker3D/'+$asset.Name) })
                if ($entry.Count -ne 1) { throw "B+ asset missing or duplicate in ZIP: $($asset.Name)" }
                $stream = $entry[0].Open()
                try {
                    $sha = [Security.Cryptography.SHA256]::Create()
                    try { $digest = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') }
                    finally { $sha.Dispose() }
                    if ($digest -ne $asset.Value) { throw "B+ ZIP hash failed: $($asset.Name)" }
                } finally { $stream.Dispose() }
            }
            foreach ($obsolete in $bplus.replaced_runtime_paths) {
                if ($entries -ccontains "Poker3D/$obsolete") { throw "B+ ZIP includes obsolete geometry: $obsolete" }
            }
        }
        if ($IncludeDecisionPlaquesV001) {
            foreach ($asset in $plaques) {
                $entry = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ceq ('Poker3D/'+$asset.path) })
                if ($entry.Count -ne 1 -or $entry[0].Length -ne $asset.bytes) { throw "Plaque ZIP missing or duplicate asset: $($asset.path)" }
                $stream = $entry[0].Open()
                try { if ((Get-FileHash -InputStream $stream -Algorithm SHA256).Hash.ToLowerInvariant() -cne $asset.sha256) { throw "Plaque ZIP SHA mismatch: $($asset.path)" } } finally { $stream.Dispose() }
            }
        }
        if ($MapV004) {
            foreach ($asset in $mapAssets) {
                $entry = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ceq ('Poker3D/'+$asset.Name) })
                if ($entry.Count -ne 1) { throw "Map ZIP missing or duplicate asset: $($asset.Name)" }
                $stream = $entry[0].Open()
                try {
                    $hasher = [Security.Cryptography.SHA256]::Create()
                    try { $digest = [BitConverter]::ToString($hasher.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                    finally { $hasher.Dispose() }
                    if ($digest -cne $asset.Value) { throw "Map v004 ZIP hash mismatch: $($asset.Name)" }
                } finally { $stream.Dispose() }
            }
        }
        if (!$OfflinePreview) {
            $requiredSteam = if ($TitleMenu) {
                @('START_HERE.txt','steam_api64.dll','steam_appid.txt','vcruntime140.dll','msvcp140.dll','licenses/assimp.txt')
            } else { @('Host.cmd','Join.cmd','steam_api64.dll','steam_appid.txt') }
            foreach ($name in $requiredSteam) {
                if ($entries -notcontains "Poker3D/$name") { throw "ZIP missing Steam playtest file: $name" }
            }
        }
        foreach ($row in $reserveRows) {
            $entry = $zip.GetEntry('Poker3D/'+$row.path)
            if (!$entry -or $entry.Length -ne $row.bytes) { throw "Reserve cashier ZIP entry missing or wrong length: $($row.path)" }
            $stream = $entry.Open()
            try {
                $sha = [System.Security.Cryptography.SHA256]::Create()
                try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                finally { $sha.Dispose() }
            } finally { $stream.Dispose() }
            if ($hash -cne $row.sha256) { throw "Reserve cashier ZIP entry hash mismatch: $($row.path)" }
        }
        if ($IncludePinballV006) {
            foreach ($row in $pinballRows) {
                $name = 'Poker3D/'+$row.path
                $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $row.bytes) { throw "Pinball ZIP missing or duplicate: $name" }
                $stream = $matches[0].Open()
                try {
                    $sha = [System.Security.Cryptography.SHA256]::Create()
                    try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                    finally { $sha.Dispose() }
                } finally { $stream.Dispose() }
                if ($hash -cne $row.sha256) { throw "Pinball ZIP hash mismatch: $name" }
            }
            $name='Poker3D/'+$pinballMarker
            $matches=@($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name) { throw 'Pinball ZIP marker missing or duplicate.' }
            $reader=[IO.StreamReader]::new($matches[0].Open(),[Text.Encoding]::ASCII)
            try { if ($reader.ReadToEnd().Trim() -cne $pinballDigest) { throw 'Pinball ZIP marker mismatch.' } }
            finally { $reader.Dispose() }
        }
        if ($IncludeBubbleSoloV007) {
            foreach ($row in $bubbleRows) {
                $name = 'Poker3D/'+$row.path
                $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $row.bytes) { throw "Bubble solo ZIP missing or duplicate: $name" }
                $stream = $matches[0].Open()
                try {
                    $sha = [Security.Cryptography.SHA256]::Create()
                    try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() } finally { $sha.Dispose() }
                } finally { $stream.Dispose() }
                if ($hash -cne $row.sha256) { throw "Bubble solo ZIP hash mismatch: $name" }
            }
        }
        if ($IncludeGalleryV002) {
            foreach ($asset in ($galleryAssets + $galleryBase)) {
                $name='Poker3D/'+$asset.path
                $match=@($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name -or $match[0].Length -ne $asset.bytes) { throw "Gallery missing, duplicate or misnamed: $name" }
                $stream=$match[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
                try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
                finally { $stream.Dispose(); $hasher.Dispose() }
                if ($digest -cne $asset.sha256) { throw "Gallery ZIP hash mismatch: $name" }
            }
        }
        if ($IncludeBubbleMultiV003) {
            foreach ($row in $multiRows) {
                $name = 'Poker3D/'+$row.path
                $matches = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($matches.Count -ne 1 -or $matches[0].FullName.Replace('\','/') -cne $name -or $matches[0].Length -ne $row.bytes) { throw "Bubble multi ZIP missing or duplicate: $name" }
                $stream = $matches[0].Open()
                try {
                    $sha = [Security.Cryptography.SHA256]::Create()
                    try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() } finally { $sha.Dispose() }
                } finally { $stream.Dispose() }
                if ($hash -cne $row.sha256) { throw "Bubble multi ZIP hash mismatch: $name" }
            }
        }
        $prohibited = @($entries | Where-Object {
            $_ -match '\.(pdb|lib|h|hpp|blend\d*|sculta|log|err|cpp|vcxproj)$' -or
            $_ -match '(^|/)(logs|steamworks|sdk|private|secrets|build)/' -or
            ($_ -match '\.obj$' -and $_ -notmatch '^Poker3D/assets/')
        })
        $prohibited += @($entries | Where-Object {
            $_ -clike 'Poker3D/assets/*' -and !(Test-PackageRuntimeAsset $_.Substring('Poker3D/'.Length))
        })
        if ($prohibited.Count) { throw "ZIP contains prohibited files: $($prohibited -join ', ')" }
        foreach ($row in $selectorRows) {
            $entry=$zip.GetEntry('Poker3D/'+$row.path)
            if (!$entry) {throw "ZIP missing roulette selector art: $($row.path)"}
            $stream=$entry.Open(); $sha=[Security.Cryptography.SHA256]::Create()
            try {
                $actual=([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant()
                if ($actual -cne $row.sha256) {throw "ZIP selector art SHA mismatch: $($row.path)"}
            } finally {$stream.Dispose();$sha.Dispose()}
        }
        foreach ($asset in $westReserveRows) {
            $name='Poker3D/'+$asset.path
            $match=@($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name -or $match[0].Length -ne $asset.bytes) { throw "West Reserve ZIP missing/misnamed/duplicate: $name" }
            $stream=$match[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
            try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
            finally { $stream.Dispose(); $hasher.Dispose() }
            if ($digest -cne $asset.sha256) { throw "West Reserve asset checksum mismatch: $name" }
        }
        foreach ($asset in $eastPortalPins) {
            $name = 'Poker3D/' + $asset.path
            $match = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
            if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name -or $match[0].Length -ne $asset.bytes) { throw "East inherited ZIP missing/misnamed/duplicate: $name" }
            $stream=$match[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
            try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
            finally { $stream.Dispose(); $hasher.Dispose() }
            if ($digest -cne $asset.sha256) { throw "East inherited asset ZIP checksum mismatch: $name" }
        }
        foreach ($asset in $portalSeamFiles) {
            $entry = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ceq ('Poker3D/'+$asset.Name) })
            if ($entry.Count -ne 1 -or $entry[0].Length -ne $asset.Value.bytes) { throw "Physical portal seam ZIP asset missing, duplicate or wrong length: $($asset.Name)" }
            $stream = $entry[0].Open()
            try {
                $sha = [Security.Cryptography.SHA256]::Create()
                try { $digest = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                finally { $sha.Dispose() }
                if ($digest -cne $asset.Value.sha256) { throw "Physical portal seam ZIP hash failed: $($asset.Name)" }
            } finally { $stream.Dispose() }
        }
        if ($CombinedInteriorV011) {
            $postimages = @($combinedRows | ForEach-Object { [pscustomobject]@{path=$_.path;bytes=$_.candidate.bytes;sha256=$_.candidate.sha256} })
            foreach ($asset in ($postimages + $combinedDependencies)) {
                $name = 'Poker3D/' + $asset.path
                $match = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name -or $match[0].Length -ne $asset.bytes) { throw "Combined interior ZIP file missing, wrong case/length or duplicate: $name" }
                $stream=$match[0].Open();$hasher=[Security.Cryptography.SHA256]::Create()
                try { $digest=([BitConverter]::ToString($hasher.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
                finally { $stream.Dispose();$hasher.Dispose() }
                if ($digest -cne $asset.sha256) { throw "Combined interior ZIP checksum mismatch: $name" }
            }
        }
        "Verified $($entries.Count) packaged files."
    } finally { $zip.Dispose() }
    if (Test-Path -LiteralPath $archive) { throw "Archive appeared during packaging: $archive" }
    Move-Item -LiteralPath $candidateZip -Destination $archive
    "ZIP: $archive"
    "SHA256: $((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash)"
} finally {
    if (Test-Path -LiteralPath $stageFull) {
        $resolvedStage = (Resolve-Path -LiteralPath $stageFull).Path
        if ($resolvedStage -eq $stage -and
            $resolvedStage.StartsWith($stageRoot+'\',[StringComparison]::OrdinalIgnoreCase)) {
            Remove-Item -LiteralPath $resolvedStage -Recurse -Force
        } else { Write-Warning "Staging cleanup refused unexpected path: $resolvedStage" }
    }
}
