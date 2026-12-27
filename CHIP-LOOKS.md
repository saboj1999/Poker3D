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
The four high denominations (500/1000/5000/10000: plum/amber/rose/porcelain)
are optional exact face/side pairs. They are now recognized by the texture
loader **by actual denomination**; they do not add new wagers, values or chip
balance/payout rules. The current six-value roulette uses its existing six
codes; the separate high-value roulette selector changes that rule set. Once
that source allows real higher-denomination roulette actions, the renderer
uses their actual amounts to select the matching art. Poker cosmetic throws
and bankroll decomposition remain unchanged. Standard retains its exact six
images; for a valid high denomination it uses the approved Deco high image
because there is no original Standard high image. A missing high pair does
not disable the base family and falls back to its 100 texture for legacy
visuals only; the authoritative amount/UI stays correct.

The optional 24-file delta ZIP contains only those missing approved images.
Unpack its assets into the authorized runtime asset source, then use
`Install-LocalCasinoAssets.ps1 -IncludeChipLooksV003High` with the existing
required root arguments and release flag. The packager also accepts
`New-PlaytestZip.ps1 -IncludeChipLooksV003High`; both verify all 24 paths,
lengths and SHA-256 hashes before copying/including them. Installation rejects conflicting existing high art and reads back all 24 destinations; the final candidate ZIP also checks exact entry count, size and SHA-256. Without the flag,
the original six-denomination distribution is unchanged. Incomplete or missing family art uses Standard and the
booth disables purchases for that uninstalled preview.

Multiplayer adds cosmetics state message 30 and two host-validated room-item
intent operations. Combine with the next planned Poker3D room-version bump,
not a separate speculative change to the protocol magic.
