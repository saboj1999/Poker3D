# Optional White House slot runtime v007
The source release deliberately keeps expanded casino artwork separate (see LOCAL-CASINO-ASSETS.md). The asset catalogue contains hashes only, not private GLBs or textures. Obtain the independently verified White-House-Slots-v007-Install-Ready.zip from the owner-authorized release directory. Extract into a prepared runtime root, then after building the regular game and installing the matching casino assets:

```powershell
python tools/Install-LocalSlotAssets.py --authorized-runtime-root <extracted-slot-runtime> --game-root <built-runtime-folder>
$env:POKER3D_ENABLE_SLOTS = "1"
# Launch the built game from that runtime directory.
```

Close the game before installing. Use the matching, separate **v007 slots gameplay release (room protocol 0x36)**, built from the catalogue and gameplay source together against the matching Caldera SDK; the catalogue PR alone does not provide gameplay. Enable the flag only on matching peers. This protocol is shared by the combined Poker3D release; clients on earlier test builds are incompatible.

The installer validates all source hashes, byte lengths and paths first, then copies and verifies every required file in a temporary directory on the destination filesystem. It preserves a fully verified prior installation during staging, invalidates an invalid old marker, and removes the old success marker before replacing any live asset. Each file is replaced atomically; after verifying every final hash and length, it atomically publishes the marker. Its first line is the exact manifest SHA-256; the second is `slot-v007-gameplay-protocol=0x36`. A failed/interrupted final install is intentionally **not** rolled back to potentially unverified bytes and leaves no valid marker. Do not enable slots until a complete rerun succeeds. If a process was forcibly terminated and left `.slot-v007-install.lock`, close all game/installer processes, confirm none are running, then remove only that empty lock directory and retry. An earlier fully verified runtime can be kept intact when staging alone fails; no simultaneous game/installer use is supported. This is a fail-closed per-file transaction, not an OS-wide power-loss recovery guarantee.

Rerun after rebuilding or changing runtime files. The installer does not download assets, touch source checkouts, change unrelated casino assets, copy artist source, or publish anything. No private GLB or texture bytes are committed. Native rendering and movement playtest still required.
