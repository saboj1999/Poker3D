param([Parameter(Mandatory=$true)][string] $ReleaseDir)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../tools/PlaytestRuntimeAssets.ps1')
$include = @(
    'assets/models/neon-signs/jackpot.neon',
    'assets/models/neon-signs/love.neon',
    'assets/models/neon-signs/white-house.neon',
    'assets/models/room-cat/poker-cat-poses.bin',
    'assets/compiled_shaders/graphics/shaders/pipelines/basic.frag.spv',
    'assets/compiled_shaders/physics/shaders/compute/physics_step.comp.spv',
    'assets/textures/hud-cash.png',
    'assets/audio/duck-squeak.wav'
)
$exclude = @(
    'assets/textures/poker3d-big-lez-choomah-atlas.png',
    'assets/models/wall-art/Frame.inl',
    'assets/audio/playlist.tsv',
    'assets/audio/song.wav',
    'assets/audio/booth-ok.wav',
    'assets/audio/check.wav.mp3',
    'assets/textures/personal.png',
    'assets/music/locally-chosen.ogg',
    'assets/models/unreviewed.glb',
    'assets/models/neon-signs/new.neon',
    'assets/compiled_shaders/../physics/shaders/compute/physics_step.comp.spv',
    'assets/compiled_shaders/graphics/shaders/extra.ps1',
    'assets/videos/sample.mp4'
)
foreach($name in $include) {
    if (!(Test-PlaytestRuntimeAsset $name)) {throw "Policy wrongly excludes $name"}
}
foreach($name in $exclude) {
    if (Test-PlaytestRuntimeAsset $name) {throw "Policy wrongly includes $name"}
}
$inventory=@(& (Join-Path $PSScriptRoot '../tools/New-PlaytestZip.ps1') -ReleaseDir $ReleaseDir -OfflinePreview -InventoryOnly)
foreach($name in $include) {
    if ($inventory -cnotcontains $name) {throw "Release inventory missing $name"}
}
foreach($name in $exclude) {
    if ($inventory -ccontains $name) {throw "Release inventory includes prohibited $name"}
}
if (Test-Path (Join-Path $PSScriptRoot '../out')) {throw 'Inventory unexpectedly staged files'}
Write-Output "PASS: $($inventory.Count) curated runtime asset paths; no copy, ZIP, app or Steam launch."
