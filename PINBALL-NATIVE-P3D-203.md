# P3D-203: Native Midnight Express integration

The local v003 handoff now binds a gameplay Caldera PhysicsPort. It remains one opt-in offline, free-play, score-only casino cabinet. There are no wagers, wallet credits, multiplayer messages or rewards. The on-disk model/surface/pivot anchors are unchanged.

**Play:** Install the exact v003 overlay in a built runtime with `tools/Install-PinballV003.py`. Set `POKER3D_ENABLE_PINBALL=1` and run `Poker3D.exe --casino-interior`. Approach the machine near (-6.6, 0, -1.73), face it and press E. Hold and release Space for the plunger; Left/Right Shift move the paddles. E or Escape leaves. R resets after three balls. Reenter to resume the same live ball; focus loss freezes gameplay.

The native game creates one Caldera spherical body per accepted plunger release, and one shared native physics tick per game frame. The authored incline, rails, bumpers/targets and compound paddle contact shapes are real Caldera bodies. The paddles use the v003 absolute angles and calibrated tapered distal colliders so the 27 mm ball can fit through the rest gap. Motion and bounces come only from the Caldera solver. Ready and result states belong to the existing Session, and score/visual effects come from its guarded event contract.

The installed SDK does not expose a public collision manifold event stream. The adapter uses actual sampled native sphere motion and bounded authored solid/rollover/spinner crossing volumes for Begin/End, with proximity/approach tests for solid responses. It does not claim GPU manifold callbacks or continuous physics collision detection. A physical exit across the lower edge sends a Drain; a rare out-of-bounds/readback failure is explicitly logged and returns the same ball to Ready without counting a drain or scoring. In the strict hidden acceptance mode that recovery is a test failure. No timers teleport a stuck ball or invent scoring.

`Poker3D.exe --pinball-native-smoke-test` runs the strict hidden native path with exact assets. It exercises the real port rather than the test-only historical solver. The fixture drives Session actions directly; the human E/Shift/Space modal is not keyboard-driven by this test.

## Forgiving lower playfield preview

The visible cabinet remains unchanged. The lower ball-return guides have
slightly wider, softer collision faces, with tips shifted inward and toward
the player-facing paddle corridor. The main paddle collider is wider and
reaches farther; the tapered nose uses 98 mm reach when down and smoothly
returns to the visible 105 mm tip when raised. The ready position, scoring,
plunger, upper enclosure and real lower drain stay unchanged.

PinballCollisionLayout.cpp locks the 27 mm sphere clearance (a continuous
16 mm band for its center through the resting pair), both raised paddle
reach witnesses, the relaxed paddle miss, and the shooter/pivot clearances.
These geometry checks are console-only. Live ball response after these
changes still needs a human playtest.

The private preview also uses a bounded 1.40–2.28 m/s launch curve, softer
rail and bumper rebounds and a quicker upstroke with a deliberate return.
A motor kick requires the sampled swing to move its fitted contact face
toward the native ball, is limited to one per press, and never teleports
the ball, manufactures a score or moves it out of a stuck state.
