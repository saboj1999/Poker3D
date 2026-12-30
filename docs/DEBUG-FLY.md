# Offline casino debug fly / noclip

From the existing offline casino interior (for example `Poker3D.exe --casino-interior`), stand on a normal surface with no game/table/menus or unsettled card/roulette round active. Press F3. The first-person inspection camera starts at your standing eye. WASD travels in the camera direction, including pitch; Space rises, Ctrl descends, and Shift increases base speed from 5 to 12 m/s. Physical walls do not restrict the inspection camera.

F3 or Esc returns to the exact original camera/grounded body, including previous perspective. Release keys/buttons before normal controls resume. Focus loss stops flight movement. The inspection camera does not move the avatar, enter seats, use items or doors, or transmit a pose. Solo gameplay routing is paused during inspection; the engine still draws the existing scene. Network host/guest and table-lab modes never admit fly. Existing F1/F2/F4/F5 debug overlays may be toggled before entering fly. No change to multiplayer protocol or movement.

Validation: CPU tests use the actual WalkController to show a wall blocking normal movement while the separate inspection camera crosses it; test admission, held-key edge, pitch, ascent/descent, rate bounds, exact return and neutral input fence. No visible/natively interactive run unless separately authorized, to preserve the user's mouse.

Deck ticket pending: localhost:4200 unavailable at implementation; no new card created or published.