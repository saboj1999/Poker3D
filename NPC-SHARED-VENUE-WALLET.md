# Shared NPC wallet and cross-venue activity seam

This slice migrates host-owned NPC chip accounts from per-game balances to
RoomPokerTables::npcWallets(), one registry per authoritative room. Each account
is keyed by stable actor id and life generation, not Steam peer or stool.
Enrollment of the same life is idempotent and never resets its existing
balance. An exclusive venue lease carries a serial; it is granted only when
the actual venue claims a seat and denied while another venue owns the actor.
Stale lease/debit/credit operations are rejected; generation renewal after
settlement retains the balance without minting. Room reset clears accounts
only at whole-room teardown, after other game bindings have been destroyed.

## Actual authority adapters

MixedPoker::Authority now uses the room registry for its existing HostTable
chip port (standalone fixtures have a private registry). A valid Poker lease
is needed before claim; the actual ChipPort reads/writes the same stable
account through the existing poker escrow engine. Normal stand releases only
after no live hand and result publication. Neutral life suspension keeps the
old lease/account until settlement, and resume renews generation, preserving
the balance. If another venue still owns the old life, renewal is refused.

CasinoRoom::Host::configureSharedBaccaratPatron connects the existing
Baccarat::HostRound wallet callback to the same registry. A lease is acquired
only at an actual permitted physical claim, and shared-mode stand is refused
while the actor has unpaid escrow. Existing custom callback fixtures retain
their historical away-settlement behavior. The normal Steam fixed Baccarat
patron now also uses the room registry rather than owning an independent
private int. Both authorities use their existing debit/refund/settlement and
round replay logic; the registry does not reproduce the game rules.

NpcVenue::Coordinator offers Poker2 and Baccarat2 through NpcActivities,
selecting a bounded deterministic preferred order, route callback and
authoritative exact foot arrival. It calls the real authority claim on
arrival, does not reserve a wallet during approach, and cannot cancel or
replace a committed action until the domain allows actual standing. The
coordinator is scoped to a single life (activity actor key includes id and
generation), and the host supplies live navigation, real card-seat proximity,
availability and clock. It is not a wire endpoint and accepts no guest
identity or guest-selected balance.

## Runtime migration still needed

Current NPF5 guest representation is intentionally unchanged in this slice:
Poker2 roaming patron 101 and fixed Baccarat2 patron 102 are separate actors,
each with one room account. This avoids implying that the fixed Baccarat
marker is the roaming Poker actor or duplicating the same actor at two
chairs. The tested same-actor coordinator is a reusable host-side seam,
not yet a live visual switch. To activate one roaming actor:

1. Retire the fixed Baccarat2 patron 102 or make it a separate truly roaming
   actor with its own account. Configure Baccarat2 SharedPatron on actor 101
   using its existing account; do not seed another wallet.
2. Build one host scheduler from NpcVenue::Coordinator, using current player
   collision controller and matched baked graph. Select poker/baccarat by
   availability/human presence plus bounded idle preference; each committed
   game retains its venue lease, physical stool and ordinary authoritative
   action/escrow until completion. A planned route does not reserve a stool.
   When interrupted before arrival, cancel and replan; after admission do not
   discard a seat/lease instead of settling the game.
3. Replace fixed-marker-only Baccarat avatar presentation with an
   authenticated actor/table/stool pose mapping from the chosen venue and
   life generation. One host actor owns one visual pose; guests are read-only.
   Coordinate a single versioned transport gate with ongoing NPF6 lifecycle
   integration. Do not treat a poker table-local index or Baccarat sentinel
   as an NPC id. This slice does not change protocol bytes.
4. When actor death occurs in Baccarat, keep its escrow lease until the
   existing Baccarat result settles, release its physical hold through a
   neutral lifecycle adapter, then renew life across both game authorities.
   Wallet renewal refuses while any old venue remains leased. The inactive
   online lifecycle adapter currently owns only Poker authority, so full
   cross-venue death/loot presentation is explicitly a follow-up.
5. Blackjack2 and future bar interactions can acquire their own venue lease
   using the same actor registry and existing actual authority debit/grant
   operations. Do not duplicate inventory or create a new initial balance.

CPU test NpcVenueCoordinator uses one actor 101, one account, real room
Poker2 hand, existing Baccarat rules/deal/settlement, actual seat admission,
installed nav cache and live support along both directions. It checks
cross-venue refusal during escrow, duplicate and stale request rejection,
and preservation after generation renewal. Production opt-in fixtures
continue to use their independent visual identities until the above
migration. No visible game or remote two-PC test is implied.
