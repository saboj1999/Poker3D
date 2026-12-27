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
## Table-local pot physics

Poker now keeps up to 64 settled or moving chip visuals per table until
payout or a new hand. The game uses fixed 240 Hz table-local disc contacts
for felt, side-to-side hits and vertical stacking. An overflowing cosmetic
pool drops new visuals, never any wager or previous settled chip. The payout
animation originates at the actual visible pot positions.

Felt taps use the existing CC0 Kenney `chipLay2` edit at reduced gain; chip
clacks use the existing CC0 `chipsCollide2` edit at a higher gain. Both are
throttled by contact type and are independent of ordinary betting cues.
No changes to poker rules, wallet, Steam packets, or roulette stacks.
