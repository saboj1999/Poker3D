# Optional White House slot runtime v007
The source release deliberately keeps expanded casino artwork separate (see LOCAL-CASINO-ASSETS.md). The asset catalogue contains hashes only, not private GLBs or textures. Obtain the independently verified White-House-Slots-v007-Install-Ready.zip from the owner-authorized release directory. Extract into a prepared runtime root, then after building the regular game and installing the matching casino assets:

```powershell
python tools/Install-LocalSlotAssets.py --authorized-runtime-root <extracted-slot-runtime> --game-root <built-runtime-folder>
$env:POKER3D_ENABLE_SLOTS = "1"
# Launch the built game from that runtime directory.
```

The slot installer validates every file before copying and verifies each destination, then writes the exact manifest-hash installation marker. Rerun after rebuilding or changing runtime files. It does not download assets, touch source checkouts, change other casino assets, copy artist source, or publish anything. All peers need the same v007 assets, enabled flag and matching slot-capable source/SDK. Slots source candidate uses private isolated room protocol 0x27; reconcile version with any other accepted protocol-changing item before a combined playtest. Without the separate gameplay source, the asset catalogue alone adds no gameplay. Native renderer and movement playtest still required.
