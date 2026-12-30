# Experimental NPF10 live population

Explicit opt-in mixed rooms retain actor 101 (actual Poker2/Baccarat2 migration,
shared account and full neutral life/loot) and actor 103 (actual Blackjack2).
`POKER3D_NPC_COUNT=2..10` defaults to 10; the eight additional IDs are 102 and
104–110. They are real host-driven walking patrons with independent room chip
accounts and stable owner identifiers, not additional human peers. Actual game
authorities are not generalized yet, so additional actors have no seat, bet,
health/loot, or inventory interaction in this slice. They roam bounded routes
among validated authored lower/upper locations; they do not magically appear
at tables or claim phantom turns. If the matching nav cache cannot supply a
complete validated spawn/route set, the extra population is disabled before
any enrollment. The existing two trial actors remain available subject to their
prior local validation.

NPF10 uses four-byte hexadecimal `NPFA` magic to preserve layout offsets; old
NPF9 rooms reject it. The new Q packet is restricted to the eight authenticated
host roamer IDs, generation 1, standing/walking interior poses only. It has no
client-intent or seat/death path. Per-peer publication is capped at four packets
per 100ms room tick, with distance-based target cadence, and guests reject
malformed/stale frames. Render instances reuse the existing avatar mesh/rig;
instances are allocated lazily within 60m and hidden outside it. Existing three
gray textures are reused in this slice, not ten final distinct native materials.
No network benchmark or frame-time assurance is claimed. Ordinary P3D protocol
and independent NPF9 venue behavior are unchanged apart from opt-in gate.

`LiveNpcPopulation` CPU target checks eight real casino paths, incremental
motion and support, exact distinct wallet accounts, no leases, packet limits and
stale/invalid IDs, using the matching baked cache. `--mixed-npc-steam-check`
exercises all three authenticated guest receivers alongside prior actor101/103
actual venue and neutral life checks; `--steam-check` is ordinary regression.
No visible native window is needed for either. Native avatar rendering and
10-actor frame/VRAM profiling remain unverified until separately authorized.

Next: generalize existing poker/card participant and life authorities for each
additional actor, with actual seat and independent wallet lease; expose the
actor-owned inventory and neutral health lifecycle for each. Extend reliable
actor enrollment/retirement and seat/life stream rather than infer authority
from Q poses. Add unique tint assets and measure shared-rig rendering on host
and client before higher population or default-on release.
