# Baccarat — readable rounds and focused table (private source review)
Base 83b62bd (actual Rev11 feedback). Both regular Baccarat solo and host had a 5-second betting window in actual app construction, 5-second result and shared .42s/.067s fast card animation. This candidate uses 15 seconds betting, 12 seconds result, Baccarat-only .66s motion / .62s stagger (4–6 card rounds settle in 2.52–3.76s). Host/solo payout authority still settles exactly once at the original phase transition; no wager or commission mathematics, stake cap, network schema, protocol, other card game clocks or physical asset changes. Focused seated HUD reports dealing until the last card settles; after that it shows result and time left. Existing away receipt remains immediate. The local result closes betting controls while displaying accepted stake labels.

B focus now frames both hands, the deal corridor and own 3 physical wager zones during open/deal; when result cards are settled it switches to a centered reading view, then returns to the own-row framing when bets open. Relaxed seat view unchanged. Actual solo rotated cards use their own local right direction for 72mm pitch, giving 9mm physical gap at every seat; online retains the original fixed yaw. Both hands preserve authored centers. Solo pointer hit mapping uses the same original physical anchors and actual projected lens. Existing Baccarat-specific HUD rows anchor to screen edges at narrower ratios, so the betting spots remain clickable. Selector moves by 20 throughout 20–200 (old endpoints retained): the existing 5% Banker commission is exact with 20-chip multiples, and Player 1:1 / Tie 8:1 / Banker .95:1 are unchanged. Other games are untouched.

Current source fixture: 2,240 focus and exact card corner checks, 252 actual bet projections plus no clickable HUD overlap, minimum 36% larger open-focus cards and 3.06x larger settled-result cards across seven ratios, 4/5/6-card sequence, 15s/12s exact solo/host receipt parity. 240 actual panel draws and 72 real pointer wagers through SDK stand-in at six viewport sizes × four chairs, HiDPI and held-pointer fence. Existing BaccaratRules, CasinoRoomReadiness, SlotCardEscrow, PlayView, BlackjackWagerMotion, BaccaratChipMotion pass. Native Caldera/Steam not executed. Matched review uses actual Rev11 emerald GLB SHA7b2232e43b364534828226660875533a4d792be606cd332a5040fe1b165814fc and I-club-forest atlas, opaque face RGB as native material, actual source camera and emitted HUD sprites. Exact model/atlas are not changed or bundled.

## V003 full-table owner refinement
The previous close result crop is replaced with one stable, north-up
focused tabletop view throughout open/deal/result. The actual Rev11
padded rail extrema are x±1.38552m and z[-.56385,+.97968]m, top y=.855m;
conservative source box and deal path are aspect-fit at 96% horizontal /
88% vertical bounds. At 16:9 all four chairs see 88.87% width and 88%
height filled by the table, the longest possible fit under the retained
HUD margins. Portrait and ultrawide remain aspect-correct, never crop
the rail; relaxed seat camera and all inputs remain unchanged. The
physical betting click still uses the actual authenticated chair's
original three zones.

Actual Rev11 felt UV mapping x=2.8u−1.4,z=1.575v−.6 is measured from
the geometry, residual under .0000001m. Printed Player and Banker
boxes have x ranges [-.4197,-.0902]/[.0916,.4211] and z[.0152,.1971].
Card labels end z=.065. Both solo and online now use the same upright
row on the printed felt, existing .126m center z and 72mm pitch,
9mm edge clearance and all card corners clear the labels/borders.
No art, stake/commission/payout, authority, timer, protocol or other
game change beyond already-reviewed v002. Source test verifies 2016
bounds/corners, 1008 physical all-chair picks, equal open/result
camera, 4/5/6 sequences, 15s/12s solo+host. Existing actual 240 panel
draws/72 HiDPI pointer wagers, BaccaratRules, CasinoRoomReadiness,
BlackjackRound and CardTableLook regressions pass. Native pending.
