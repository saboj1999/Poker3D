# P3D-203: Native Midnight Express integration

The local v003 handoff now binds a gameplay Caldera PhysicsPort. It remains one opt-in offline, free-play, score-only casino cabinet. There are no wagers, wallet credits, multiplayer messages or rewards. The on-disk model/surface/pivot anchors are unchanged.

**Play:** Install the exact v003 overlay in a built runtime with `tools/Install-PinballV003.py`. Set `POKER3D_ENABLE_PINBALL=1` and run `Poker3D.exe --casino-interior`. Approach the machine near (-6.6, 0, -1.73), face it and press E. Hold and release Space for the plunger; Left/Right Shift move the paddles. E or Escape leaves. R resets after three balls. Reenter to resume the same live ball; focus loss freezes gameplay.

The native game creates one Caldera spherical body per accepted plunger release, and one shared native physics tick per game frame. The authored incline, rails, bumpers/targets and compound paddle contact shapes are real Caldera bodies. The paddles use the v003 absolute angles and calibrated tapered distal colliders so the 27 mm ball can fit through the rest gap. Motion and bounces come only from the Caldera solver. Ready and result states belong to the existing Session, and score/visual effects come from its guarded event contract.

The installed SDK does not expose a public collision manifold event stream. The adapter uses actual sampled native sphere motion and bounded authored solid/rollover/spinner crossing volumes for Begin/End, with proximity/approach tests for solid responses. It does not claim GPU manifold callbacks or continuous physics collision detection. A physical exit across the lower edge sends a Drain; a rare out-of-bounds/readback failure is explicitly logged and returns the same ball to Ready without counting a drain or scoring. In the strict hidden acceptance mode that recovery is a test failure. No timers teleport a stuck ball or invent scoring.

`Poker3D.exe --pinball-native-smoke-test` runs the strict hidden native path with exact assets. It exercises the real port rather than the test-only historical solver. The fixture drives Session actions directly; the human E/Shift/Space modal is not keyboard-driven by this test.
