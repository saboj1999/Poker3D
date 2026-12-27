# Combined v032 upper wall and physical doorway floor repair

Install the exact composed pair, not either source overlay alone. tools/Compose-UpperWingOverlays.py validates both approved archive hashes, overlays exactly 48 authored seam BIN bytes plus accessor-bound metadata per wing, and preserves all appended v032 wall bytes and material changes. Full raster verification reproduces the six existing authoritative deck corrections, with no removed cells.

Inputs: White-House-Physical-Portal-Seam-Assets.zip and White-House-Upper-Wall-v032-Runtime-Overlay.zip, plus the verified v031 Rev06 release baseline. The exact input and composed asset hashes are in tools/UpperPortalSeamRuntimeAssets.json. tools/UpperWallV032RuntimeAssets.json records the historical wall-only art and is not an install contract here.

    python tools/Compose-UpperWingOverlays.py --released-baseline BASE_ZIP --seam-zip SEAM_ZIP --wall-zip WALL_ZIP --old-grid ORIGINAL_GRID --seam-grid src/CasinoStairGrid.inl --output NEW_OVERLAY_ROOT

Export the original grid from src/CasinoStairGrid.inl at 9762c96 to a separate text file. The output contains assets/ and the verification receipt. Install with tools/Install-LocalCasinoAssets.ps1 -ReleaseV010 -PhysicalPortalSeamOverlayRoot NEW_OVERLAY_ROOT -AuthorizedRuntimeRoot BASE_RUNTIME -GameRoot BUILT_RUNTIME. The installer checks the matching executable marker and both exact wing hashes before and after copying. The packager also checks the resulting ZIP; run tools/Check-UpperPortalSeamAssets.py PLAYTEST_ZIP --playtest for independent readback.

The local fixture uses protocol 0x3A. When changing the final release protocol, update room wire, slot marker/installer/packager, seam manifest and executable marker together. Share only private playtests with matching builds. No authored meshes or runtime binaries are committed.
