# Poker3D bar stool

Spot authored this static Sculta model from Jake's request: a low swivel-style stool with a black padded seat, brass piping and foot ring, walnut seat pan, and a dark pedestal. The seat height is about 0.51 m for the 0.81 m table. This is a visual prop; seating interactions and collision are not implemented.

Regenerate the source GLB with Sculta from this folder:
```powershell
sculta eval --strict --scene --out bar-stool.glb stool.sculta
```

From the repo root, run `node tools/prepare-table-materials.mjs bar-stool` to bake the Caldera import variant and its procedural diffuse textures. Poker3D loads the variant once and instantiates it at four floor anchors. The dealer side stays open.
