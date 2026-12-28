# Blackjack shared-chip ceiling correction (private source candidate)

Baseline release: 6f288d5c45d8eb3be469fd45a8745271e1bdc2de.
The shared wallet serializes at most 1,000,000 fictional chips. Before
this change a legal initial 999,995 balance, a 10-chip wager and natural
21 (25 gross) produced 1,000,010; the wallet state encoder returned empty.
A second reproduction starts 999,985, wagers 10, leaves the unfinished
table, buys 15 chips at the cashier, then receives 25 gross: 1,000,015,
again unencodable. No artificially high starting wallet is required.

The starting wager now fits the current wallet and worst legal natural
return. Double/split must fund their extra stake and all still-live
existing and resulting hands' possible gross returns. Busts free their
own potential return; no unseen dealer or shoe information is consulted.
Rejected actions do not debit. Existing exact settlement amounts remain
unchanged; winnings are never clamped. This does not migrate already
invalid historical balances.

Pending or live Blackjack escrow blocks cashier exchange and new card
wagers elsewhere until settled, including while away. Conversely a
new Blackjack wager cannot begin over another unresolved card wager.
Current actions and clocks continue. Ordinary multiple Baccarat stakes,
seat claims, roulette/slot/poker behavior, payouts, wallet limits and
wire fields/IDs are not redesigned. Host is authoritative; UI mirrors
available controls. Solo selector downselects to a legal even stake.
Existing online selector remains fixed at 10 and disables when unsafe;
variable online stake selection is a separate feature.

Checks: BlackjackCap (16,050 initial boundaries and exact split/double
cases, wallet serialization), BlackjackEscrowCap (solo away, real
multi-table host, old/replay and generation isolation, Baccarat repeated
bets), BlackjackCapHud (actual UI), BlackjackRound, BlackjackSoloClock,
BlackjackHud, BlackjackCardLayout, SlotCardEscrow, CasinoRoomReadiness,
CasinoCardRoom and host clock fixture. Independent demo exercised 16
solo states and 96 source-rendered viewports, 2-player online split,
recipient-private dealer cards and real wire decode. All ordinary demo
outputs were byte-identical before and after candidate. Native Caldera
runtime/Steam transport still require developer verification.
