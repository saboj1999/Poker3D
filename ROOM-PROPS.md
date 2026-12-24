# Back-wall room props

Cashier left, Night Shift jukebox right, both face into the 9 x 8 m poker room.
Both have engine static boxes fitted to the asset bounds. Player and orbit
camera block against the same bounds; the center dealer board route stays open.
F1 toggles the existing physics-box overlay. These props are scenery only;
no audio, cashier interaction, or exchange logic was added.

Editable originals: out/prop-drafts. To regenerate, run Blender in background
with tools/Bake-RoomProps.py, passing the Poker3D root and original draft folder
after --. It flattens GLB transforms and generates a diffuse texture swatch
per material for the current Caldera loader. Runtime preview:
out/win-room-props/Release/Poker3D.exe. Network protocol unchanged.

The prize booth is on the right side wall and faces inward. Its static hitbox is shared with player and camera clearance. The current Windows preview is out/win-prize-booth/Release/Poker3D.exe. Ticket exchange and inventory are not wired yet.
