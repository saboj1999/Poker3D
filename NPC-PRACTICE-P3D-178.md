# P3D-178: offline NPC practice foundation

## Playable slice

Run the normal offline casino executable with '--casino-interior'. The Grand
Hall's legacy solo Poker 1 table has three grey patrons, using the same
player rig, locomotion/sit animations and real local Hold'em opponents as
before. They approach their own stool, wait, depart if nobody plays, and
return after a short break. A real player's first hand or next-hand request
waits until the patrons have arrived. A patron in a live hand never leaves
its seat; standing/returning does not rewrite chips, bets or results. A
failed route does not move a patron through scenery; if the initial authored
routes cannot all be established, the original stationary solo practice
mode remains available.

This is an offline, single-player feature only, not an online NPC claim.
It is not a simulated Steam peer, and does not fill any human invite slot.
It is deliberately isolated from Steam rooms and special smoke/test modes.

## Interface and test

NpcPractice::Navigate is a function taking two world foot positions and
returning optional foot-position waypoints. The currently installed SDK has
no baked navmesh, so the first implementation uses short radial paths,
sampled at no more than 8 cm against the same WalkController used by the
human avatar and exact level-floor support. Each route ends at a validated
stool approach before the sit pose is committed. The reusable callback can
later wrap CAL-128 findPath. No engine dependency or extra GPU meshes are
introduced; only three small grayscale palette textures.

tests/NpcPractice.cpp exercises the production roster, controller checks,
admission, the same existing Hold'em bot decision policy and ledger.
The native release should be tried manually with an actual game session
before broadening the rollout.

## Outstanding from the existing P3D-178 ticket

- Full-complex baked navigation, obstacles/people avoidance and floor changes;
  pick other table IDs and game types, rather than three local Poker 1 stools.
- Independent NPC inventory, health, death, loot/respawn lifecycle.
- Stable multiplayer NPC namespace, replicated roster, pose and seat
  ownership independent of the four human invite slots, session snapshots,
  late joins/disconnects and actual host/guest poker admission.
- More varied decision policy and schedules; currently the existing
  practice opponent strategy and local deterministic timers are retained.

Do not introduce NPCs by impersonating vacant Steam peer IDs. The online
ledger, seat and snapshot contracts are currently sized to four authenticated
human participants; expanding them is a separate protocol/authority slice.

## CAL-128 optional installed-SDK integration

With the staged SDK containing Caldera/Physics/Navigation.h, add
-DPOKER3D_NPC_NAV=ON to your normal CMake configure options. Build
Poker3DAssets (normal ALL target) to compile the offline baker, verify all
six authored room and stair routes, and copy assets/nav/casino.nav and its
source-content metadata into the executable runtime. The generated graph
key includes gameplay source/headers, walk mask, configuration, baker and
installed navigation header; modifying them causes automatic regeneration.
The executable compiles that fingerprint into its loader. It refuses
missing, stale or damaged graph files and retains short local authored routes.
No cache is shipped in source control; no runtime bake is attempted.

When a verified cache is loaded, the legacy offline Poker 1 patrons keep
their existing seat admission; one may take a longer break toward the lobby
wing and return, including when a human wants to start a hand. The callback
can find routes on either level; the actual walk controller revalidates
every route edge and exact stool approach and each incremental movement.
Blocked movement stops at the last valid location; retries are bounded by
a wait timer. It does not claim avoidance of live players or loose items
not represented by the existing controller, or production multiplayer NPCs.

Headless fixture:
  cmake --build <build> --config Release --target NpcNavRuntime
  <build>/Release/NpcNavRuntime.exe <build>/casino-<fingerprint>.nav

The fingerprint comes from <build>/casino.nav.metadata. This test uses
registered chairs and gameplay support for upstairs/out-and-back queries,
actual local seat admissions, walking, a blocked runtime step and Hold'em
ledger conservation. No Vulkan window is required.
