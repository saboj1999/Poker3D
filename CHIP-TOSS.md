# Online multiplayer chip toss

Private playtest: out/dist/Poker3D-Phase3-ChipToss.zip.
Use this build on every PC: network protocol 5 intentionally rejects older builds.
Host snapshots carry public committed chips by physical stool and a hand ID.
Positive deltas play the local chip animation; duplicates and a late join's
baseline do not replay previous bets. The next hand clears the previous pot
visuals. Poker rules, payouts, and card visibility are unchanged.

Verified: MSVC phase 2 regression; two complete hands over a local Steam host
and three socket-pair guests, all agreeing on toss deltas; packaged render smoke.
Remote PCs and the actual visual toss over a live multiplayer session remain
for playtesting.
