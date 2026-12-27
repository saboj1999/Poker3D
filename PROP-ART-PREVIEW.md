# Poker3D prop art inspector

Run `Poker3D.exe --prop-art-preview` from the built game's directory. Left: House Seven. Right: Vesper. Press `1` to replay the short cosmetic accent, `2` for the longer flourish, or `Esc` to close. The inspector is a local, game-logic-free scene. Vesper is not in the prize catalog and cannot be equipped or used in gameplay.

House Seven keeps the existing prize path, palm mount, and world placement. Existing confirmed presentation cues play the short visual accent when held, without changing the avatar controller or any gameplay rules. The longer flourish is preview-only, not a new control or game mechanic. The Vesper inspector reuses two fixed, disjoint parts to reproduce its authored shell movement and decorative reel flourish at the original pivot.

The two original GLBs and the Vesper inspector parts need their matching PNG atlases under `assets/textures/`. If staging over a previous playtest, copy the new asset pairs last so the old `pistol-caldera.glb` does not replace House Seven. The sample arrays are compact shell transform tracks from the approved art delivery; the runtime does not allocate a mesh per frame.

Run `Poker3D.exe --prop-art-smoke-test` for the hidden Vulkan check. It verifies both models can be loaded and drawn, neutral grip alignment, sampled movement, and a stable object count.