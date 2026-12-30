# Casual pacing phase 1 — private candidate, timer only

| Gameplay | Previous | Proposed phase 1 |
|---|---:|---:|
| Blackjack betting window (solo and host) | 5s | 15s |
| Blackjack seated host decision | 20s | 30s |
| Blackjack away grace | 30s | unchanged |
| Blackjack host result | 5s | 12s |
| Poker solo/bot inter-action pause | .48s | 1.25s |
| Poker solo completion pause | .75s | 8s |
| Poker full-room first hand | 5s | unchanged |
| Poker full-room post-result auto start | 5s | 12s |
| Poker partial-room auto start | 15s | unchanged |
| Poker unanimous vote minimum display | 3s | 6s |
| Bubble shared/solo shooter | 5s | 10s |
| Bubble shared/solo result | 2.5s | 5s |
| Baccarat host betting (shared constant) | 5s | 15s |
| Baccarat solo betting and both result windows | 5s | unchanged in this phase |
| Bubble betting, dice roll; roulette | unchanged | unchanged |

No change to wallet settlement, payouts, card/dice outcomes, chess clocks,
wire message definitions, or existing poker decision deadline (none). Solo
Blackjack has no seated forced decision timeout. Phase 1 deliberately does
not slow the card motion itself: action availability, authoritative turn
timing and hidden information must be designed together in phase 2. A longer
host deadline includes existing ordinary card animation, not yet a guarantee
of thirty readable seconds following a later, deliberately slower reveal.
Phase 2 proposes a 3s host presentation lead followed by the full 30s host
deadline; its measured 2.56s render normally fits, but delayed client packets
or very slow client rendering cannot promise a full 30s after local readiness
without an additional acknowledged protocol. Client controls wait for actual
render readiness; the host remains authoritative and away grace stays 30s.
The phase-2 requirement is to gate input until cards are readable and to
reserve the full action window after a bounded presentation grace, while
keeping authority and away receipts truthful. No player-facing native claim.

The Poker full-room result countdown preserves the initial five-second
waiting-to-play and the ordinary fifteen-second partial-room fallback. Votes
are still unanimously eligible, reset on seat changes, and cannot move a
hand past its six-second minimum. No changes to game engine or future-card
visibility in this phase. The host Baccarat betting change is an explicit consequence of the shared
cardBettingMs constant, not a separate rules change. The approved Baccarat
15s betting / 12s result and visual anti-spoiler candidate (#399) overlaps
that exact 15s host constant and supplies the solo and result timing; preserve
its other source changes in the final composition, not a duplicate or rollback.

Source CPU tests: PokerNextHand, PokerEveryoneSeated, PokerAutoStart,
PokerPhase2, BlackjackSoloClock, BlackjackCap, BlackjackEscrowCap,
CasinoRoomReadiness (exact +/-1ms authority, rounded seconds wire),
BubbleSolo, BubbleRoomHost, BubbleRoomClient. Steam loopback and native
application remain unverified (SDK headers not present here).

## Owner refinement v006 (supersedes timings above)
Exact private composed #399/406 parent 7eaba82e. Source only, PR55 unchanged.
BJ host 15s bet, 3s bounded card presentation, 45s after actual host grant,
8s resolved (3s reveal + 5s readable); away30s unchanged. Solo BJ no forced
decision, results stay until explicit next wager after actual card readiness.
Poker solo 1.25s action/bot spacing, 5s after staged result, unlimited player
decision. First host hand 5s/15s full/partial unchanged; post-result both use
the actual terminal prior board. Measured source renderer in 16 actual
host/view scenarios (two/four peers, fold/showdown every street):

| Completion | Reveal measured | Vote opens | Auto next |
|---|---:|---:|---:|
| Fold | 0 | 3s | 5s |
| River showdown | 2.15s | 6s | 8s |
| Turn all-in | 3.80s | 8s | 10s |
| Flop all-in | 5.35s | 9s | 11s |
| Preflop all-in | 7.10s | 11s | 13s |

Baccarat 15s bet, 2.52–3.76s sequential reveal, 9s total host result.
Solo actual renderer-ready result starts a fresh five-second dwell once;
late rendering cannot prematurely expire it. Away receipt remains prompt.
Bubble 15s bets /10s shooter /900ms roll /5s result; roulette15s bets
/ unchanged wheel /5s result. No new countdown on active Poker decisions.
Host lead is a bounded presentation budget, not a per-client render ACK;
delayed clients can see less local time, input and anti-spoiler gates still
wait for actual local readiness. Exact +/−1ms boundary tests, original
payouts/escrow/hidden cards preserved. No native or public PR claim.

## Final composition: confirmed wallet values stay live

The wallet and both inventory stats views always display the latest confirmed
Money, Chips and Tickets, including while a hand is active, during a staged
reveal, and when another game settles. The staged card/result projection still
controls card visibility and timing; a confirmed wallet credit may therefore
arrive before the visual result. This follows the explicit player requirement
for immediate actual balances rather than concealing or freezing the ledger.
Current NPC labels/actual mixed recipients are retained, and NPC Blackjack
keeps its existing bounded host decision path; human reveal lead is unchanged.
