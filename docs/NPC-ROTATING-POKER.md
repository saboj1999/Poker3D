# Experimental rotating Poker2 (NPFE / version 14)

The mixed Poker2 table still grants only one NPC ledger/physical seat lease at
a time. The primary migrating actor101 retains its own lifecycle identity.
Additional existing room-owned accounts register with the actual authority;
none are authenticated human peers. Their validated approach acquires their
own existing ledger lease only at real seat admission. The unchanged Hold'em
state machine deals their cards, chooses NPC actions and settles the exact
actor account. Actual stand requires no active participation and publication
of the settled result. The roster now rotates one additional patron between
real Poker2 and Baccarat2 activity ports; unavailable venues are skipped and
other walkers remain independent. No claim all ten play concurrently.

Primary death/resume releases only a lease owned by the primary actor, never
another actor's idle or active lease. The registered-actor neutral lifecycle
seam `suspendRegisteredNpc`, `retireSettledNpc`, `resumeRegisteredNpc` drops
physical occupancy and action rights while retaining the dealt identity and
wallet lease until the actual result is published. CPU tests verify this
seam. This independent branch does NOT activate extra life events in a live
hand. The combined extra-lifecycle integration must keep its active-lease
guard until it connects this exact settlement path and tests the full relay.

NPFE is the experimental protocol succeeding the independent NPFB branch;
NPFC/NPFD were reserved by the separate additional lifecycle integration.
Extra seated Poker2 Q frames require a matching authenticated actor-addressed
actual mixed view, correct stool, and exact authored anchor. The existing
Baccarat Y owner stream remains unchanged apart from negotiated magic. Ordinary
P3D multiplayer is unchanged. Native avatar rendering/frame-time profiling
remain unverified. No live game window is required for CPU/Steam checks.

`tests/RegisteredPokerAuthority.cpp` is a standalone MSVC /W4 /WX test of two
actual rounds, actor-specific conservation, primary respawn preserving another
actor's lease, and extra neutral death/settled generation renewal. The existing
windowless `--mixed-npc-steam-check` extends the ten-ID walking/101 migration/
106 actual Baccarat/103 Blackjack proof with a registered extra actual Poker2
participant and all three authenticated guest seat/settlement views.

## Combined NPFF integration (source gate pending)

Combined with additional-roamer lifecycle and typed collection. The opt-in NPFF gate rejects experimental versions NPF1–NPFE. Roaming pose uses U (Q remains the authenticated loot intent); seated view requires current-life plus actual owner authorization. Idle fresh-life account renewal updates the exact registered poker identity in one authority operation. Terminal life events for additional patrons with any active venue lease fail closed; their escrow and current seat remain unchanged until settled. A future neutral lifecycle adapter must suspend the actual venue and hold escrow through publication before accepting those deaths. Primary migrating 101 retains existing lifecycle. Exact combined native acceptance is pending; independent NPFE/NPFD results are not substituted.
