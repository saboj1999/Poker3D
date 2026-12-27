# Traditional Craps / Bubble Craps: shared deterministic first-pass rules core

Exact release 9762c96. This is a private independent source module, not live gameplay, UI, a network protocol, or a release merge. The repository currently has only optional CrapsPreview scenery. Both future game presentations must reuse this single owner-controlled round core. Fictional chips only.

## Implemented first pass
- Four stable participant slots with host-provided seat generation/availability and an authoritative ledger snapshot. Pass and Don't Pass chips 1/5/10/25/50/100/500/1K/5K, max 128 pre-roll actions per player. Debit once; undo last action on come-out, not during locked point. Both line bets accepted; no field/come/odds/place/prop bets or timed/automatic chip spending.
- Two host-supplied independent six-sided dice. Come-out 7/11 Pass win, 2/3 Pass loss, 12 Pass loss and Don't Pass push; point 4/5/6/8/9/10. Point hit Pass win, 7-out Don't Pass win, other rolls retain locked point. Even-money winner receives 2× committed stake (gross), push returns stake, loss returns zero. No prize tickets, cash or changes to any existing wallet/economy rules.
- Versioned host transaction guards stale/repeated roll/debit/refund. Settle/cancel atomic across all participants; identity generation mismatch or unrepresentable wallet rejects without mutation. Conservative gross return reservation 2×all committed stakes, respects existing shared 1M chip representation and other unresolved game exposure. Disconnect keeps original generation's escrow until settled or host-authorized refund. Do not prematurely reuse seat generation. Last payout data is internal authority data, never a public snapshot of losing players' stakes.
- UI can show point OFF/ON+n, two dice, current own bet totals, own gross/net result and available balance; table public point/dice are nonprivate. Reuse approved chip selector values where suitable. Traditional table and Bubble machine controls/camera differ, rules do not.

## Explicit integration dependency / no native claim
The actual room adapter must check accepted pose/role, current seat generation, sequence and round/version server-side; only host draws random dice and calls hostRoll. The caller must atomically commit Round+host-owned ledger (not a displayed wallet), reserve unresolved exposure in *all* wallet mutators and retain original disconnected escrow. Cashier and other game admission must honor outstanding stakes. Confirm separate shared/solo wallet paths, RNG fairness, identity cleanup, mixed table actions and reliable validated transport. No guessed new message IDs, no wire bump, no main.cpp/SDK changes in this item, no real-money functionality. Before a presentation PR, owner approves exact rules/controls and actual matched SDK native solo/host/guest and physical placement tests.

## Test
g++ -std=c++20 -O0 -Isrc tests/CrapsRound.cpp -o craps-round && ./craps-round

Exhaustive ordered dice-pair outcomes for come-out + all six points (252), each with real representative debit/settlement and stale rejection. Also checks bar 12 and all four participants, both-line stakes, exact cap win, invalid dice/point/amount/role, locked point, generation reuse rejection without partial settlement, host cancellation/refund, shared external reserve and bounded histories. Source-only fixture, no renderer or multiplayer test claim.
