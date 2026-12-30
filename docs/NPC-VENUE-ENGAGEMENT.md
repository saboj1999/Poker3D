# NPC venue engagement: Rev16 trial

The existing opt-in multiplayer population has two genuine registered roaming
venue slots (Poker2 and Baccarat2), each with its own existing exclusive wallet
and seat authority. Previously all eight additional patrons shared one single
global route/actor slot, leaving one venue empty unnecessarily. This change
plans each supported venue independently, prioritizes occupied tables and the
nearest eligible idle actor, and uses two bounded navigation queries per tick.
The two validated venue-adjacent public aisle routes are seeded near the real
entrances. No seat or wallet is acquired before an actual supported route and
arrival pass. A patron never holds two venue leases.

Patrons stay for two to four completed rounds when people are present. A
primary migratory actor waits through three rounds, then rotates; an empty table
is abandoned after patient bounded dwell. Busy/settling accounts always hold
their rights until the actual venue releases them, including when another
patron is simultaneously using another venue. Poor/failed route candidates
rotate, and stalled walking routes replan instead of remaining frozen. Idle
patrons briefly face nearby authenticated real visitors and pause; this is a
nonverbal social behavior, not a fabricated dialogue or network request.

The poker bot now recognizes visible made hands using only its own two hole
cards and the revealed public board. No opponent hole cards or future deck
are inspected. Existing legal action checks, fictional currency, wallet
limits, human-only ordinary mode and blackjack dealer/action behavior remain.
The optional NPC trial still has one NPC seat per current real Poker2 and
Baccarat2 authority, plus the existing Blackjack2 patron. It does not invent
additional card table seats, add autonomous chess/roulette/slots, or pretend
unimplemented venues support NPCs. No new protocol fields or assets are needed.

CPU acceptance `tests/NpcConcurrentVenues.cpp` exercises the actual room
ledger/venue APIs with the existing navigation cache: both distinct actors
seated, two active rounds, independent leases and exact settlement; seats
remain after completion, social idle has no wallet or movement mutation.
`MixedLiveRouterSteamCheck.h` adds actual host+three guest simultaneous active
venue/pose verification. Existing lifecycle/navigation/wallet regression tests
are preserved. A two-PC visible interaction/playtest remains a production signoff.
