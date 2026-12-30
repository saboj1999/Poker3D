# Seated camera regression repair

The solo and multiplayer poker draw paths previously replaced any held
right-mouse zoom with an unrelated static fitted frame. First-person play now
keeps its freely chosen eye, yaw and pitch, and draws the actual HoldZoom
lens (including wheel changes). H/K peeks and the third-person oblique
overview retain their existing priority and framing.

Roulette's B betting view had been framing the entire furniture and wheel
instead of the actionable number felt. The revised fitted camera uses the
authored polygons plus chip-height margin, a 58-degree oblique seat-side
look, and the actual selector height/framebuffer aspect. The local body is
masked only in first person or during the focused transition; other players
remain visible. The mouse pick ray and render share the same lens/basis.
A click must also match the last actually drawn stable betting projection
(table, seat, logical/framebuffer dimensions, position, orientation, lens).
A resize, transition or different seat does not reuse an unseen projection.
Roulette's existing wheel spin orbit, B/escape and relaxed zoom are unchanged.

CPU tests use the actual installed SDK Camera API and Camera.cpp source and
check both poker and roulette world table origins, every seat, mouse wheel
bounds, 12 viewports including HiDPI, all actual felt centers/near-edges,
stale views and wheel/return transitions. Real interactive rendered gameplay
still requires the matching private playtest.
