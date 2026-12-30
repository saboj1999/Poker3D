# Shared host room actor collection

RoomActors::Collection stores existing virtual Net::Pose data alongside
typed stable actor address, current local life generation, inventory owner,
scene, analytical collider guide and authority/alive flags. The room
collects authenticated humans from its real pose stream and a separately
registered current-life patron supplied by the host NPC lifecycle. A
legacy peer mapping is present only on humans. Human actor generations
are room-local and advance on departure/return or successful respawn;
they are not sent on the existing human packet format.

The ordinary already-resolved human PartyHit result now resolves a
current typed actor via this collection before the existing host effect
receiver and unchanged packet publication. The room patron result
receiver resolves its current provider record the same way and applies
the already-established ActorHealth life transition. Wrong room,
invalid/stale/read-only/dead actors and duplicate revisions do not mutate
the lifecycle. No recipient identity comes from an untrusted guest health
message.

The existing abstract item implementations still take legacy
PartyToys::Targets (fixed human slot array). Their input is now a
compatibility projection of the collection, preserving exact original
human pose coordinates and active/interior flags. They still do not
select NPCs: their fixed-array selection and callbacks are coupled to
each individual item implementation. This change deliberately does not
alter their selection equations, behavior, or health amounts. A future
generic effect producer must consume the typed actor list, emit a stable
current-life resolved health result through OnlineItemRoom, and preserve
the intended game semantics. Current regular gameplay does not yet
generate NPC-addressed health effects without that producer conversion.
No real-world weapon implementation, new combat mechanic, packet
format, or guest authority has been introduced.
