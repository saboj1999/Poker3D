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

The private preview also uses a bounded 1.40â€“2.28 m/s launch curve, softer
rail and bumper rebounds and a quicker upstroke with a deliberate return.
A motor kick requires the sampled swing to move its fitted contact face
toward the native ball, is limited to one per press, and never teleports
the ball, manufactures a score or moves it out of a stuck state.

## Private V006 integration candidate â€” next playtest

This is the simulation-led V006 board from the exact independently reviewed archive, **not the V007 elevated spur**. V007 remains a separate 3D native calibration and scoring gate; do not combine it with V006 without support/rail/rollback tests. The original approved V003 files are untouched and can be restored with the old source, but the V006 executable fails closed without its own marker and all 126 required files. Install into a built runtime (not source):

```
python tools/Install-PinballV006.py --game-root <built-runtime> --overlay White-House-Midnight-Express-v006-Simulation-Led-REVIEW.zip
```

Archive SHA256 d707f876aacf870eda2ef13c5774d7ca08cb23d721d5b28c65e8042f59ec8ac8. Build source at this exact candidate, then use `-IncludePinballV006` in New-PlaytestZip.ps1 (the legacy flag is accepted as alias only; it will still require the V006 exact executable/assets). 80 normal model/texture files + 46 exact compatibility baked models; manifest SHA256 df6a8fe324c49fe96983711e915c76f1892f55b21ab86730af86a942644ce94f. Same placement, same cabinet identity, score-only, existing Steam online host/guest handoff + explicit offline launcher. **Native SDK/Steam playtest still outstanding**.

The actual existing native adapter now uses 31 authored model rail spans, moved pops and banks, three top rollover sensors, both solid triangle slings with only the internal active face scoring, spinner's two supporting posts, native contact and pose-based 4 scoreless route signals. The thick outward backstop on outer rails retains the authored inner face. A real center drain crossing is required; unrelated falls/escapes are logged as failure/recovery, never treated as a scored natural drain. No new payout, currency, protocol ID, packet layout, host authority or participant changes.

Same-ball weak-launch recovery: the body must settle at its physical stop (source old simulation found return near s=.058) for .35 s before it is parked exactly at the solver readback. No teleport, new body/count/score, timer drain or synthetic key-driven boost. User must release and deliberately hold/release Space again; closes/focus loss cancel charge without replacing returned body. Same body is reactivated and propelled from actual previous position. Existing Ready phase and transmitted actual ball coordinates make the cue available to guests without changing the wire.

CPU/source checks: `PinballNativeV006Port.cpp` uses a test-only recording Caldera API stand-in and injected readback, exercises the actual Port and Session plus real online Authority and 78-byte frame encoding (guest first, same-body return and turn retained, one center-drain handoff). It does **not** implement a physics solver or claim a native run. Exact geometry + all 126 runtime SHA pins and URI closure/rerun/tamper tested. Existing event/room/online/presentation/placement/input/core CPU regressions passed. The old 264/264 modeled V006 trajectories remain test-only directional evidence, not native physics.

Jake must run `--pinball-native-smoke-test` and existing hidden online smoke with real matched Caldera SDK, then test actual E/Space/Shift in solo and two Steam clients with a guest-first turn. Verify both peers have same build and V006 marker; check low charge natural return/retry, no early handoff, inlanes/outlanes, actual flipper hits, center drain, target/lane score, no stalls or side falls. New native smoke retries bounded same-ball rests without treating them as drains, rejects a changed body. Do not merge or ship if native traversal or scoring fails. No GPR/GDF approval yet.


### Rev13 four-cabinet integration
Replay base: d56adcfd242104b54aecbdca6239c8b54de5f65a. Exact V006 art, rails, pivots,
installer and manifest hashes are unchanged. Keep all four current cabinet
origins, shared model/mesh loading, individualized translated physics, room
session numbering, tagged authority/replica transport, and queue clearance.
Every new fixture and shooter-return sample uses its own origin; no shared
ball or re-created return body. Four-cabinet native diagnostic permits bounded
same-body retries on the returning cabinet only. Rev13 queue/recovery and
geometry package validation remains intact.

CPU-only MSVC gates: all 14 Pinball test suites, including the new
PinballV006FourCabinetReplay (416 fixture/paddle bodies across 4 real placement
origins, 168 boxes, same-body returns, independent center drains and tagged
wire frames, 4 visual instances sharing meshes), current placement 6,915
samples, exact runtime 126 pins, installer idempotence/tamper rejection.
The port and presentation API stand-ins do not solve real physics or render
Vulkan. Native/Steam playtest remains the developer's gate.
