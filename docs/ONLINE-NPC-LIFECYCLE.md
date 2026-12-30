# Host-owned mixed NPC life adapter (not an active protocol)

OnlineNpcLifecycle.h extends the existing one-patron MixedPoker authority
without changing NPF3 admission, pose codec, main loop, weapon/item code,
or ordinary P3D rooms. The neutral health receiver uses RoomPatron domain,
a stable patron ID and current generation, and the existing ActorWorld
registry for host-side authority and strictly newer event revision checks.

The death transition releases the mixed table's physical seat and applies
its ordinary disconnected participant settlement. The old identity and
chip account remain retained until the result has been published. The
patron cannot act or claim another seat while dead. A twenty-second timer
then waits for a room-approved spawn and the completed result publication;
the same ID gets the next generation, full vitals, remaining inventory
and its unchanged bankroll. No starter or bankroll is minted on respawn.

The room must reserve a distinct PrizeSession inventory owner for the
patron. Loot intent includes current corpse identity, one-time connection
sequence, location and expected instance/revision. Host resolves a current
authenticated human connection to their authorized inventory owner and
position; it validates range and scene visibility using the existing
world interaction policy before an atomic transfer. The same item cannot
be claimed twice, including after a reconnect. Full inventory leaves the
source untouched. No loot amount or human owner can be chosen by intent.

PublicState is a read-only host-authenticated guest presentation snapshot;
Replica rejects cross-room, stale revision, previous-generation or
same-life resurrection frames. Public state contains no private inventory.

Integration seam: room host must own this adapter beside the mixed table
and shared PrizeSession, feed approved movement/spawn and neutral
ActorHealth events, mark actual result publication, derive the human
connection context and occlusion check, then replicate life snapshots and
loot requests using a negotiated future protocol. Guest render must bind
current-life avatar poses to public life status and clear/recreate
articulation as generations change. Do not send these new snapshots on
unchanged NPF3. No production event source or online death/loot UI has
been added; current mixed Poker2 and existing four-human transport remain
unchanged until the seam is explicitly integrated.
