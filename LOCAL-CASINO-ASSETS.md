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

## Private Gunther v059 profile (#330)

The default build and current v053 asset pins are unchanged. The **full**
approved v059 cache (35 slots / 1,596 poses / 186,519,080 bytes) is a separate
native profiling candidate, not an automatic fallback or default. It has a
different room protocol (0x25 in the isolated item; rebase after any preceding
protocol item). All Steam peers must use the same opt-in build and exact assets.

1. Extract the authorized, hash-verified Gunther-v059-Developer ZIP in a
   separate staging directory. Run `node tools/Stage-GuntherV059.mjs
   <extracted-approved-pack> <new-empty-overlay>`. It verifies the exact full
   CAT1, manifest, atlas, GLB, 35 contiguous rows and native file format before
   writing a separate four-file runtime overlay. Never select the legacy
   23-slot cache or the optional 1200-frame temporal reduction for this item.
2. Merge the verified overlay into a copy of the authorized matching v0.1.0
   runtime source folder (preserve original backup; only the four exact paths
   from LocalCasinoAssets-GuntherV059.json change). Build into a fresh folder
   with `-DPOKER3D_GUNTHER_V059_FULL=ON` and the exact matching Caldera SDK.
   The generated gunther-profile.txt marker and embedded executable marker must agree. Install via
   `./tools/Install-LocalCasinoAssets.ps1 -ReleaseV010 -IncludeGunther
   -GuntherV059Full -AuthorizedRuntimeRoot <merged-verified-runtime>
   -GameRoot <fresh-built-runtime>`. Both installer and packager reject
   profile mismatches, and the full candidate verifies post-copy and post-archive SHA values; use -GuntherV059Full when packaging that test build.
3. Native gate before default promotion: compare same machine/base commit,
   baseline versus full opt-in. Measure first draw and allocation failure,
   peak system RAM/VRAM, frame time p95/p99 at idle/poker/rare dance, host and
   guest, multiple reconnects, animation transitions and petting. Old cache
   787 frames; full eager uploads all 1,596 (raw vertex+index proxy 937.54 MiB,
   not measured VRAM), so stop on memory regression or frame stalls. Cache
   optimization is a separate item. Keep both source and runtime rollback.

All 35 cache slots become renderable and wire-valid in the full candidate.
Natural rare Dance/ArchBack/RollOver policy is preserved; no new rare roll
on either poker table's active hand, shared 150-second cooldown, no repeat.
Contextual additions: stationary startle on fresh disturbance at clear
ground (outside active hand/pet), authored exact near-quarter-turn during
existing food/water/mouse alignment with root yaw committed once, Heavy
Landing after existing table descent. TurnRight has seeded schedule evidence;
TurnLeft has exact context and wire tests but was not seen in ordinary route
sample. HopMedium, Squat and LandSoft still need an appropriate gameplay
context, and an autonomous table approach/Up/Settle route is not newly
enabled without actual geometry/native collision checks. Existing demo
table interactions remain. The package does not claim 35 naturally
scheduled clips or live-engine testing. No unrelated cat prop or extreme
experiment changes. Source manifest's historical 1,568 distinct-mesh metric
is retained unchanged; the actual full loader uploads 1,596.
