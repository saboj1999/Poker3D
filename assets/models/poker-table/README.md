# Poker3D table

Original static Sculta asset made by Spot from Jake's brief. `poker-table.glb` is the render mesh, 2.50 × 1.16 × 0.81 m. The floor-centered origin and +Y dealer side refer to the Z-up Sculta source; the exported GLB follows glTF's Y-up convention. Bottle-green velvet and black leather are material colors and roughness, not baked textures or normal maps. Four brushed-metal cup recesses, a divided chip tray and three deck wells are real modeled cavities. The deep green surface, dark wood pedestals and slim brass trim are original.

`poker-table-collision.glb` is an independent, low-detail static collision proxy: a solid top and two supports with feet. Attach it to a static body when placing the model in Caldera. Cups and storage are intentionally simplified in collision. Do not render the proxy; it is not yet wired into a game scene.

Regenerate with the installed Sculta CLI from this directory:

```powershell
sculta eval --strict --scene --out poker-table.glb table.sculta
sculta eval --strict --scene --out poker-table-collision.glb collision.sculta
```

Blender is only used for checking and rendering a reference preview; it does not modify the Sculta geometry.

The game loads poker-table-caldera.glb. Regenerate that variant with node tools/prepare-table-materials.mjs from the repo root after changing the Sculta original. The script bakes instance translations and adds UVs and external procedural diffuse textures. No engine-side changes or normal maps are required. The Poker3D room shaders interpret the velvet texture alpha as a specular mask (20/255); the table remains opaque.
