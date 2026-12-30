# Resolved room actor health receiver

This is the common host-only result seam, not a hit or targeting system.
ResolvedActorHealth::ResultEvent carries the authority room epoch and an
ActorHealth::Event (stable actor domain/ID/current life, newer revision
and already-resolved absolute health). OnlineItemRoom owns this receiver
and clears its callback on every room begin/reset. Its ordinary human
PartyHit effect results now pass through the same host router, preserving
their existing serialized event, cause, local life token and publication.
The registered RoomPatron callback uses the existing host life authority;
the developer neutral trigger and CPU/socket fixture now feed the real
OnlineItemRoom result path. A guest or old room cannot apply a result,
and the room patron's current-life revision fence rejects replays.

No regular gameplay producer currently emits a RoomPatron result.
OnlineItemRoom::toyTargets uses a fixed Net::capacity array of
authenticated human poses; PartyToys owns fixed human-slot health and
recipient callbacks, and RoomItemWire::PartyHit identifies a human slot.
Changing any particular item selection or target calculation is out of
this change. To activate ordinary NPC gameplay health, a future generic
game actor list must supply stable recipient identities to existing
already-resolved effect results and call
OnlineItemRoom::receiveResolvedActorHealth({roomEpoch, actorHealthEvent}).
There is no new item or damage calculation and no network guest health
intent. Existing NPF6 life/loot protocol, ragdoll and inventory behavior
remain separate and unchanged.
