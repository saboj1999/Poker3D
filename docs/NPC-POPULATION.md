# NPC host population foundation

The independent `NpcPopulation::Roster` capacity defaults to 10 (maximum 12
alongside the existing four human registry slots). It owns stable IDs 101–112,
current generations, unique inventory owner IDs and per-actor movement/goal
state, not Steam peer identities. The existing NPF9 actual migrating patron and
Blackjack trial remain unchanged. This new scheduler is **not installed into
the live room yet**: its test adapters represent the future generalized venue
interface, not real additional poker/card participants.

Actual authorities supply availability, verified navigation, support-step,
claim, settlement, release and neutral-life callbacks. The scheduler reserves
only a planning goal, commits domain occupancy through claim at arrival,
never creates a second wallet, and leaves after confirmed settlement. The
wallet registry keeps leases through lifecycle suspension; renew rejects an
unpaid old generation. Planning rotates deterministic preferences per actor,
with a round-robin maximum two expensive route queries/tick, 4096 points/90s
travel cap, and clamped 0.1s incremental movement. Stale/unavailable routes
replan. Source ID ownership conflicts are rejected before initial enrollment.

Each peer has its own snapshot cursor (max four poses per collection; near
10Hz, middle 2Hz, far 0.5Hz target cadence; new generation/death priority).
The read-only replica checks authenticated-host context, generation/revision,
finite position, typed venue and duplicate seat. `visible` supplies a bounded
per-instance view; one shared rig/mesh constant and stable gray tint avoid
allocating distinct rig assets. These are CPU contracts only: no new NPF
packet, live avatar pool or actual bandwidth/frame-time claim. Eventual wire
must add a negotiated actor-addressed roster/reliable seat/lifecycle stream,
with snapshots separate and stale/out-of-order seat handoffs reconciled before
rendering. Actual authorities must support independent table instances, each
providing safe approach/seat mappings, player admission and persistent escrow.
Do not instantiate this roster alongside the fixed NPF9 trial until existing
actor IDs/accounts are migrated rather than duplicated.

Standalone CPU test: `tests/NpcPopulation.cpp` (MSVC /std:c++20 /W4 /WX,
`src` and installed GLM include directories). Ten independent simulated
patrons contend for six seats across two distinct venue adapters. Tests cover
exact account conservation, two path queries/tick, unique seats and inventory
owners, neutral death with retained escrow and new generation, distance-limited
replication, unauthorized/stale frames, and render culling. No native window.
