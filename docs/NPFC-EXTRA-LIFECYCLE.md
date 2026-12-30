# NPFC additional roaming patron lifecycle

This opt-in experimental branch extends the verified NPFA ten-ID room.
Only the eight additional host-roaming actors (102,104–110) are changed:
each owns independent PlayerVitals, life/event generation and a distinct
reserved PrizeSession owner ID, with a one-time starter. Existing actor101
Poker2/Baccarat2 migration and escrow and BJ103 are unchanged. Ordinary
P3D rooms do not negotiate NPFC. NPFC rejects NPFA and the parallel NPFB
candidate; consolidate capabilities into a new common gate before sharing.

Host neutral health results route through ActorWorld at an exact current
life. Death stops navigation immediately and clears the route. A twenty
second timer then waits for a supported, unoccupied rest spawn; the same
stable ID advances generation, renews its existing wallet account, and
keeps remaining inventory. No starter or bankroll is issued again. These
extras remain roam-only: if a future venue owns an active wallet lease,
death is rejected until that authority provides its safe settlement
departure contract rather than inventing a result or discarding escrow.

NPFC life/loot shapes also accept the eight roaming actor IDs. Roaming
pose uses a separate U tag and current positive life generation; life
state is sent first and each peer receives at most four actor updates
per batch. Guest life replicas reject old revision/life, and a dead actor
has no live pose. Dead presentation uses the independent existing grey
avatar with sampled-floor articulation; the normal pickup HUD selects
the aimed corpse torso only after ordinary item pickup. Host resolves
active authenticated human identity, current room, approved standing
interior position and visibility/range, then performs an exact atomic
inventory transfer once. Dead actors publish a cleared or next offer.

Developer fixture only: in an opt-in mixed room, host may set
POKER3D_NPC_LIFECYCLE_DEV=1 and press Ctrl+Shift+5 inside to emit a
neutral zero-health result for the first live additional roaming actor.
Ctrl+Shift+4 remains the original actor101 neutral fixture. No regular
NPC-addressed gameplay health producer or item/weapon behavior has been
added. Visible articulation and physical E input still need an authorized
playtest. The shared resolved actor collection integration can extend its
host provider using LiveRoam::registerActors/states/health; this branch
starts from NPFA before that parallel integration.
