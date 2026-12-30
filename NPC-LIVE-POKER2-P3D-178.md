# P3D-178: opt-in mixed live Poker 2

This candidate connects the previously isolated mixed poker authority to
the actual casino room router and existing game presentation. It is an
**experimental opt-in single table**, not the default casino and not a
full NPC rollout. All participants must run the matching build and set:

    POKER3D_ENABLE_NPC_POKER=1

Then use the existing Steam host/join title menu (or existing host/join
CLI). Without that environment setting ordinary human-only multiplayer
uses the same P3D protocol and all tables remain human-only. A mixed host
and ordinary guest, or earlier NPF1/NPF2 experiment, cannot join each other;
NPF3 is the deliberate new mixed-room handshake. Slot asset feature state
must also match. There is no automatic conversion of an existing room.

## The playable scope

Poker 2 (west room) owns ONE independently identified seated grey patron,
ID 101 generation 1, fixed stool index 2. The NPC starts seated for this
controlled test; no teleport/path simulation is added. Existing chair
collision is retained and the host rejects human claims for the occupied
NPC stool. The actual shared RoomPokerTables wallet and host poker rules
drive this table; its unused legacy second-table authority never advances.
Poker 1 remains the existing human-only poker table. Other games, services
and their existing P3D messages remain on the normal dispatch path.

The NPC acts from its own legal options with existing opponent strategy
and a short host-side decision delay. A real seated human is required to
start a hand, so NPC-only sessions do not mint wagers. The usual timer,
leave-after-hand, standing/reseat reservation, next-hand voting, chip
settlement and human ticket award mechanisms remain the existing paths.
The NPC's balance is separate; no NPC prize/cashier transaction is made.
The host's administrative index is reserved internally even while the
host stands: this controlled test supports host + up to two guests at
Poker 2 plus one NPC, or up to two guests + NPC if host is standing. A
fourth authenticated human remains free to spectate or play Poker 1.

Human seat/action requests continue through the established authenticated
P3D seat and poker intent paths. Host mixed views explicitly encode
transport-generation identity, table-local participant identity, dealt
identity and current physical stool. A separate NPF3 patron pose is
authorized by that registry. Host and guests display the patron using a
single independent grey avatar instance, sharing immutable rig mesh IDs
with the existing player renderer, not filling a Net::Room peer slot or
recoloring a human. Guest view recipient is translated for private cards,
turn checks, chip styles, action labels, next-hand UI and persistent
tracker. Dealt cards and payout visuals stay at their actual dealt stool.
Human turns and ticket award eligibility remain transport-ID based; a
spectator never receives a private hand. An old standing participant
index is reclaimed only after its finished reward was published, preserving
a confirmed receipt; reconnect uses a new transport generation.

## Validation (no visible launch)

- tests/MixedRoomRouter.cpp covers simultaneous ordinary and mixed tables,
  pending other-game escrow only inhibiting the intended mixed table,
  cross-table reservations, occupied NPC stool, private recipient/card
  mapping, actual shared wallet away debit/credit/reseat, settlement,
  human reward eligibility, controlled participant-index reclaim, reset.
- Poker3D.exe --mixed-npc-steam-check runs the previous mixed protocol
  authority fixture AND the new live router fixture over actual Steam
  socket pairs, using authenticated legacy seat/action requests for both
  tables, normal P3D cashier-wallet and Poker 1 view, independent NPF3
  Poker 2 view and NPC pose. It does not open a window or invite accounts.
- Poker3D.exe --steam-check continues to test ordinary human-only mode.
- Native release compile and source/CPU presentation checks do not replace
  a real rendered host+client acceptance. No game window was opened.

## Remaining P3D-178 scope

A real two-machine rendered session must verify the independent patron
model/animation, HUD/peek visuals, all normal game interactions and remote
Steam reconnect with the opt-in environment. NPC path navigation is
still the separate offline CAL-128 provider; the current seated test
cannot claim roaming multiplayer NPCs. Integrate an independent
multi-NPC activity/lifecycle registry and approved nav routes, then
inventory/health/loot and more casino games in bounded follow-ups.
Do not let NPCs impersonate transport peers; no combat or health
producer was added here. Do not package this experiment as release-ready
before the combined branch and live visual regression are reviewed.
