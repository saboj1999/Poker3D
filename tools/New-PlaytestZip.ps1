[CmdletBinding()]
param(
    [string] $ReleaseDir = 'out/win-steam-playtest/Release',
    [string] $ArchivePath,
    [switch] $OfflinePreview,
    [switch] $TitleMenu,
    [string] $VisualStudioRoot,
    [string] $VcpkgShare,
    [switch] $SkipRuntimeCheck
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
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
    'assets\models\poker-table\poker-table-caldera.glb',
    'assets\models\bar-stool\bar-stool-caldera.glb',
    'assets\models\avatar\avatar-eye-caldera.glb',
    'assets\models\pendant\pendant-caldera.glb',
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
foreach ($item in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $release $item) -PathType Leaf)) {
        throw "Required runtime file missing: $item"
    }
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
    foreach ($dll in Get-ChildItem -LiteralPath $release -File -Filter '*.dll') {
        if ($dll.Name -match '^(steamclient|tier0_s|vstdlib_s)|^steam_api\.dll$|^steamnetworkingsockets\.dll$' -or
            $dll.Name -match '^(msvcp|vcruntime|concrt|ucrtbased).*d\.dll$') {
            throw "Unexpected Steam client or debug DLL in Release: $($dll.Name)"
        }
        if ($OfflinePreview -and $dll.Name -ieq 'steam_api64.dll') { continue }
        Copy-RuntimeFile $dll.FullName $dll.Name
    }
    if (!$OfflinePreview) { Copy-RuntimeFile $steamIdPath 'steam_appid.txt' }

    # Allow only compiled/render-ready asset formats; do not include source
    # Blender/Sculta rigs, developer metadata, shaders, SDKs, or log files.
    $runtimeAssetExtensions = @('.glb','.gltf','.bin','.obj','.mtl','.png','.jpg','.jpeg','.dds','.ktx','.ktx2',
                                '.wav','.ogg','.mp3','.flac','.spv','.ttf','.otf')
    $assetRoot = (Resolve-Path -LiteralPath (Join-Path $release 'assets')).Path.TrimEnd('\')
    foreach ($file in Get-ChildItem -LiteralPath $assetRoot -Recurse -File) {
        if ($runtimeAssetExtensions -notcontains $file.Extension.ToLowerInvariant()) { continue }
        $relative = $file.FullName.Substring($assetRoot.Length+1)
        if ($relative -match '(^|\\)(logs|debug|sdk|steamworks|private|secrets|build)(\\|$)') { continue }
        Copy-RuntimeFile $file.FullName (Join-Path 'assets' $relative)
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
    if (!$SkipRuntimeCheck) {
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
