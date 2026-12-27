# Optional local casino assets

A clean checkout runs the original playable poker room by default. The White
House Grand Palace preview uses separately supplied art. Without the matching
assets, the expanded casino and its Steam room modes report that those assets
are needed rather than loading an incomplete scene or joining with a different
collision layout.

Use an authorized, already-prepared runtime asset folder for **interior v027**
and the **OmniCare 25K No Live Lights** static exterior with its node transforms
baked into the geometry, plus the v022 roulette set, matching stools and bars.
The optional v053 Gunther cache and texture use the matching authored version.
Download archives and raw artist source files are not part of this repository.

From a PowerShell prompt, where the source folder contains the verified
caldera-ready `assets/` tree:

```powershell
./tools/Install-LocalCasinoAssets.ps1 -AuthorizedRuntimeRoot <prepared-runtime-folder> -GameRoot <built-runtime-folder>
# If you also have the verified optional Gunther v053 runtime files:
./tools/Install-LocalCasinoAssets.ps1 -AuthorizedRuntimeRoot <prepared-runtime-folder> -GameRoot <built-runtime-folder> -IncludeGunther
```

The installer verifies the manifest hashes before copying. Build Poker3DAssets
before staging into the built runtime directory. Run the installer again after rebuilding. Run the game from its runtime directory so
both the renderer and the preflight find `assets/`. Steam playtests separately
need an authorized SDK installation, and the SDK and DLLs are not in Git.

The jukebox ships empty. See [local jukebox setup](JUKEBOX-LOCAL.md) for adding
tracks that you are authorized to use. Neither music nor the optional painting
texture is copied by the asset installer. Do not commit privately supplied art,
generated pose caches, tracks, or distributor bundles.

## Deco playtest runtime assets

For the Deco casino, use an already-authorized, prepared runtime folder from
that exact build. It uses the v031 interior, updated regular tables, bar glass,
and the Deco HUD. This art and optional Gunther cache are not included in Git.
Do not substitute v027 files when using this manifest.

    ./tools/Install-LocalCasinoAssets.ps1 -Deco -AuthorizedRuntimeRoot <prepared-runtime-folder> -GameRoot <built-runtime-folder> -IncludeGunther

The manifest documents relative paths and checksums only. It does not download
anything or provision songs, private launchers, optional paintings, developer
SDKs, or executables. Use the local jukebox setup for authorized music.

## Current renderer options

Use the matching CAL-129/CAL-134 material SDK for imported transparency and
emission. The 2,500 m exterior view and per-frame zoom use the local Caldera
view-projection update described in [renderer setup](RENDERER-SETUP.md).
The indoor render distance remains 250 m.

To prepare the matte carpet overlay from an authorized, unmodified v027 runtime
asset tree, run the command below after preparing local files. It writes a
separate overlay and hashes without modifying source assets. Apply that overlay
after the usual installer. Skip it if the material pass is already applied.

    python tools/StageCarpetSpecular.py <authorized-runtime-folder> <new-output-folder>

## Poker3D v0.1.0 runtime assets

The public source branch keeps the existing public art and four cleared
recorded Foley edits. Review artwork and other privately supplied files are
not in Git. The full casino preview uses an authorized **prepared runtime**
from the matching build; a raw artist ZIP or older playtest does not satisfy
the exact path and checksum list.

First build with the matching Caldera SDK and keep its generated shaders and
dependencies with the executable. Then run the following against the two built
runtime folders (not a source checkout):

    ./tools/Install-LocalCasinoAssets.ps1 -ReleaseV010 -AuthorizedRuntimeRoot <authorized-prepared-runtime> -GameRoot <built-runtime>

Add `-IncludeGunther` if you have the six exact local Gunther files, including
the separately supplied pose cache. The installer checks the entire selected
set before copying any file. The manifest lists local relative asset paths and
SHA-256 values only: no media downloads, private jukebox tracks or catalogs,
optional painting, compiled shaders, SDK, DLLs, or executables. With no
authorized runtime, the offline table lab is the source-only preview; the full
casino is not provisioned by a Git checkout. Use the same build and prepared
assets on all Steam peers (room protocol `0x22`).
