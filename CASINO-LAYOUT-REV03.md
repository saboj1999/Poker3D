# White House layout: Revision 03

The v031 shell stays in place. The walk mesh and placement use the same
shell-local coordinates. P1 retains its original anchor, and relocated online
tables retain their IDs.

- Grand Hall: P1, R1 and both Blackjack tables; cashier service faces inward
  from the east, prizes face inward from the west. The rear main bar is unchanged.
- Northwest: P2 in the Poker Room. Northeast: R2 in the Roulette Room.
- Southwest: both Baccarat tables and Chess. Both Baccarat and Blackjack tables
  are selectable in solo, with separate round state and a shared wallet.
- Upstairs: Reserve Poker, Roulette, Baccarat and Blackjack preview art and
  the Reserve bar. Reserve previews have no gameplay IDs, wagers or active
  seats. The craps rooms, cafe, snack bar, and slots remain future placements.
- Eight downstairs and eight upstairs guest areas each have a jukebox.
  Audio is room/floor-gated, with up to 18 m distance falloff. Each client
  uses its own authorized track catalog rather than receiving music over Steam.
  This floor plan uses room protocol 0x1E.

The current working cashier and prize counters stand in for the proposed
purpose-built cashier and prize frontage.

## Local Reserve art

The supplied developer ZIPs contain the Caldera-ready GLBs. This script
stages the preview models and their image dependencies without modifying Downloads:

    python tools/Stage-Revision03ReserveArt.py ~/Downloads <reserve-overlay>

After staging the matching v031 runtime, copy the overlay assets directory
into the built runtime only. Verify against ReserveAssetManifest.json.
Source and seat behavior do not depend on the optional Reserve variants.

## Optional downstairs regular Craps preview

The regular v003 assembly is scenery in the East South Room, centered at
shell (39.4, 0, 0.98) / world (43.4, 0, 8.98) meters. It does not change
the upstairs Reserve placeholder, the existing jukebox, or any game index.
No chairs, dice, bets, prompts, or payouts are installed.

Stage the exact developer ZIP (or the supplied Drive wrapper) in a separate
overlay and merge its fifteen verified runtime assets into the built runtime:

    python tools/Stage-RegularCrapsPreview.py <developer-or-drive-zip> <overlay>

Copy the complete group of three matching visual models and twelve textures.
Missing/incomplete groups create neither models nor collision. Boxes use the
table collision envelope, felt surface, rail clear span and individual cup
proxies from the v003 authoring data. Cup proxies are not interior drink
collision; the felt/rails only obstruct walking and ordinary scene objects.
The regular visual has no effect on the floor above it.
