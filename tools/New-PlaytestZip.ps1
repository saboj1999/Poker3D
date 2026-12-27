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
    [switch] $GuntherV059Full,
    [string] $PrivateJukeboxWav
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot "PlaytestRuntimeAssets.ps1")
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
# Full Gunther is opt-in and may only be packaged from its matched build.
$guntherMarker = Join-Path $release 'gunther-profile.txt'
. (Join-Path $PSScriptRoot 'GuntherFullProfile.ps1')
$fullGuntherBuild = Test-GuntherV059FullProfile $release
if ([bool]$GuntherV059Full -ne [bool]$fullGuntherBuild) { throw 'Gunther profile/build mismatch: use the explicit full-cache profiling build and -GuntherV059Full together.' }
if (!$GuntherV059Full) {
    $posePath=Join-Path $release 'assets/models/room-cat/poker-cat-poses.bin'
    if (Test-Path -LiteralPath $posePath -PathType Leaf) {
        $poseFile=[IO.File]::OpenRead($posePath)
        try {
            $reader=[IO.BinaryReader]::new($poseFile)
            if ($poseFile.Length -ge 16) {
                $magic=$reader.ReadUInt32();$vertices=$reader.ReadUInt32();$indices=$reader.ReadUInt32();$frames=$reader.ReadUInt32()
                if ($magic -eq 0x31544143 -and $frames -eq 1596) { throw 'Full v059 cache cannot be packaged in baseline profile.' }
            }
        } finally { $poseFile.Dispose() }
    }
}
if ($GuntherV059Full) {
    $guntherPins = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'LocalCasinoAssets-GuntherV059.json') -Raw | ConvertFrom-Json)
    foreach ($pin in $guntherPins) {
        $file = Join-Path $release $pin.path
        if (!(Test-Path -LiteralPath $file -PathType Leaf) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $pin.sha256) {
            throw "Missing or different Gunther v059 profiling asset: $($pin.path)"
        }
    }
    $playtestRuntimeNames += @('assets/models/room-cat/CatClipsV059.inl','assets/models/room-cat/cat-pose-manifest.json')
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
    'assets\textures\hud-inventory-atlas.png',
    'assets\textures\poker3d-holdem-atlas.png',
    'assets\textures\avatar-red-player-color.png',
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
foreach ($item in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $release $item) -PathType Leaf)) {
        throw "Required runtime file missing: $item"
    }
}

$assetRoot = (Resolve-Path -LiteralPath (Join-Path $release 'assets')).Path.TrimEnd('\')
$runtimeFiles = @(Get-ChildItem -LiteralPath $assetRoot -Recurse -File | ForEach-Object {
    $relative = 'assets/' + $_.FullName.Substring($assetRoot.Length+1).Replace('\','/')
    if (Test-PlaytestRuntimeAsset $relative) {
        [pscustomobject]@{ Source = $_.FullName; Relative = $relative }
    }
})
$runtimeDlls = @('assimp-vc143-mt.dll','glfw3.dll','kubazip.dll','minizip.dll','poly2tri.dll',
                 'pugixml.dll','vulkan-1.dll','zlib1.dll')
foreach ($name in $runtimeDlls) {
    if (!(Test-Path -LiteralPath (Join-Path $release $name) -PathType Leaf)) {
        throw "Required runtime DLL missing: $name"
    }
}
$required = @($required) + @($runtimeDlls)
foreach ($item in $required | Where-Object { $_ -like 'assets\*' }) {
    if (!(Test-PlaytestRuntimeAsset $item)) { throw "Asset policy excluded required file: $item" }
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
    if ($GuntherV059Full) { Copy-RuntimeFile $guntherMarker 'gunther-profile.txt' }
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
        if ($GuntherV059Full) {
            # Re-read exact archive bytes; do not trust staging-only filenames or hashes.
            foreach ($pin in $guntherPins) {
                $name = 'Poker3D/'+$pin.path
                $match = @($zip.Entries | Where-Object { $_.FullName.Replace('\','/') -ieq $name })
                if ($match.Count -ne 1 -or $match[0].FullName.Replace('\','/') -cne $name) {
                    throw "ZIP Gunther v059 pin missing, differently cased or duplicate: $name"
                }
                $stream=$match[0].Open()
                try {
                    if ((Get-FileHash -InputStream $stream -Algorithm SHA256).Hash -ne $pin.sha256) { throw "ZIP Gunther v059 hash mismatch: $name" }
                } finally {$stream.Dispose()}
            }
            $markerEntry=@($zip.Entries | Where-Object {$_.FullName.Replace('\','/') -ieq 'Poker3D/gunther-profile.txt'})
            if ($markerEntry.Count -ne 1 -or $markerEntry[0].FullName.Replace('\','/') -cne 'Poker3D/gunther-profile.txt') { throw 'ZIP missing or duplicate full Gunther profile marker.' }
            $stream=$markerEntry[0].Open()
            $reader=[IO.StreamReader]::new($stream)
            try {if ($reader.ReadToEnd().Trim() -cne 'v059-full;protocol=0x25') { throw 'ZIP Gunther profile marker mismatch.' }} finally {$reader.Dispose()}
            # Prove archived executable is byte-identical to the embedded-marker verified input.
            $exeEntry=@($zip.Entries | Where-Object {$_.FullName.Replace('\','/') -ieq 'Poker3D/Poker3D.exe'})
            if ($exeEntry.Count -ne 1 -or $exeEntry[0].FullName.Replace('\','/') -cne 'Poker3D/Poker3D.exe') { throw 'ZIP missing or duplicate Gunther executable.' }
            $stream=$exeEntry[0].Open()
            try {
                if ((Get-FileHash -InputStream $stream -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath (Join-Path $release 'Poker3D.exe') -Algorithm SHA256).Hash) { throw 'ZIP Gunther executable SHA mismatch.' }
            } finally {$stream.Dispose()}
        }
        if (!$OfflinePreview) {
            $requiredSteam = if ($TitleMenu) {
                @('START_HERE.txt','steam_api64.dll','steam_appid.txt','vcruntime140.dll','msvcp140.dll','licenses/assimp.txt')
            } else { @('Host.cmd','Join.cmd','steam_api64.dll','steam_appid.txt') }
            foreach ($name in $requiredSteam) {
                if ($entries -notcontains "Poker3D/$name") { throw "ZIP missing Steam playtest file: $name" }
            }
        }
        $prohibited = @($entries | Where-Object {
            $_ -match '\.(pdb|lib|h|hpp|blend\d*|sculta|log|err|cpp|vcxproj)$' -or
            $_ -match '(^|/)(logs|steamworks|sdk|private|secrets|build)/' -or
            ($_ -match '\.obj$' -and $_ -notmatch '^Poker3D/assets/')
        })
        $prohibited += @($entries | Where-Object {
            $_ -clike 'Poker3D/assets/*' -and !(Test-PlaytestRuntimeAsset $_.Substring('Poker3D/'.Length))
        })
        if ($prohibited.Count) { throw "ZIP contains prohibited files: $($prohibited -join ', ')" }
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
