# Offline NPC lifecycle development slice

This extends the local casino practice roster only. Patrons 101–103 own
separate PlayerVitals and PrizeSession cells. They use the existing
authoritative Holdem forceFold departure semantics; committed wagers remain
in the hand and the established single settlement edge handles payouts.
A dead patron cancels navigation and releases its reserved practice seat,
cannot act or enter another hand, and resumes at its validated away point
after twenty simulation seconds. Respawn preserves ID and remaining
inventory, increments life generation, and does not issue another starter.

NPCs currently receive the existing one-time developer starter item.
Look at the actual fallen torso from within pickup range and press E to
transfer one owned item into the next available inventory cell. The normal
world-item pickup HUD/arbitration is reused. Item ID, revision and current
corpse generation are checked; full inventories leave the item untouched.
Ordinary item pickup wins if both targets are available; active menus,
seated play, walls/fixtures and exterior scope suppress corpse pickup.

Developer-only neutral death fixture:
- Start the existing offline casino mode with POKER3D_NPC_LIFECYCLE_DEV=1.
- Ctrl+Shift+1/2/3 triggers the neutral lifecycle event for the corresponding
  patron. It is not a gameplay combat bind or network message.
- Ctrl+Shift+L exercises the nearby authority transfer for fixture use.
- Standing patron falls use the actual sampled-floor articulated avatar
  solver; a seated patron first relocates to its validated chair approach.
- After respawn, articulated state is cleared for its existing avatar slot.

The actor-scoped receiver now accepts authority-issued absolute health
snapshots via ActorHealth::Event. Stable practice IDs and life generation
are distinct from Steam slots; each current life accepts strictly increasing
nonzero revisions, rejects old lives, duplicate/stale revisions, invalid
health, unknown actors, and repeated death. The local human's existing
health notifications use the same dispatcher and retain their original
death-token behavior. The developer neutral fixture emits through this
same receiver; no parallel lifecycle path exists.

The current roster is offline-only, uses three reserved rendering/stool
slots and lacks a production source of NPC health changes. Actual engine
rigid-body joints, general online actor lifecycle, dedicated NPC loot menu,
persistent population and broader game admission remain future work. Do not
interpret this as a tested multiplayer or gameplay damage implementation.
