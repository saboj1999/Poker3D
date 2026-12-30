# NPF6 experimental corpse pickup follow-up

This candidate extends the verified NPF6 life trial with two messages for
the same opt-in room gate. It must be consolidated into the next combined
experimental version before distributing; do not mix a build from before
these messages with this candidate. Ordinary P3D transport is unchanged.

The host publishes only the current first available corpse item as a
public loot offer (room epoch, life state revision, corpse identity,
cell, immutable item instance/revision and catalog kind). A guest will
display the offer only when it matches the authenticated current life
snapshot; a newer life snapshot discards the old offer. The existing
world-item pickup UI wins over corpse pickup. When standing inside, aim
at the actual articulated torso and press E. Clients request the specific
offered item; the host resolves authenticated connection generation,
room epoch, live human current position and shared inventory owner,
checks corpse generation and visibility/range/seat state, and atomically
transfers ownership. Ordinary inventory replication publishes the new
cell; the updated corpse offer is empty or the next remaining item.

No ordinary gameplay NPC health producer exists; use the neutral host
developer lifecycle trigger documented in NPF6-NPC-LIFE.md. No extra
weapon behavior, NPC combat, or ordinary nonexperimental protocol changes.
Physical E input and rendered corpse/HUD remain to be reviewed in an
authorized playtest; the local Steam fixture tests the authenticated
offer/intent and exactly-once ownership transfer.
