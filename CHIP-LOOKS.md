# Ticket chip looks (White House v003)

At the Prize Booth, go to the last page. **Standard** is the original
appearance. **Heritage** is available without a purchase. **Art Deco** and
**Reserve** each cost **10 Tickets**, once per room session. Unlock and Equip
are separate. Chip looks are visible to everyone; they change poker bankroll,
thrown chips, payout chips and roulette slate stacks, not denominations or
wagers. The lobby host checks the booth location and ticket balance. Offline
uses the same one-time rules. This is a cosmetic reward using game Tickets
only; no real money or saved account entitlement.

Install the unmodified local artwork from the approved developer ZIP:

    python tools/Stage-Chip-Looks-v003.py "<Downloads>/White-House-Chips-v003-Developer.zip" "<overlay>"

Copy the resulting overlay's assets into the authorized game runtime. The
three texture families retain their subfolders; never flatten them over the
standard set. The overlay preserves all 60 PNGs and writes SHA256 sums.
The four high denominations in the archive are art only; runtime still uses
1/5/10/25/50/100. Incomplete or missing family art uses Standard and the
booth disables purchases for that uninstalled preview.

Multiplayer adds cosmetics state message 30 and two host-validated room-item
intent operations. Combine with the next planned Poker3D room-version bump,
not a separate speculative change to the protocol magic.
