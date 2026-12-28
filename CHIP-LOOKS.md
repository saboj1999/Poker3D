# Ticket chip looks (White House v003)

At the Prize Booth, go to the last page. **Art Deco** is the default House
style, unlocked at no cost for all new solo or hosted room players.
**Heritage** (classic) and **Standard** (legacy appearance) are also free to
equip. **Reserve** is reserved for an explicitly authored playable upstairs
table. Current upstairs table models are visual-only and the Reserve cashier
does not exchange or claim looks yet. The downstairs booth displays Reserve
but will not unlock/equip it or charge any Tickets; its original 10-Ticket
price and artwork remain available for a separately approved claim feature.
Already-owned Reserve masks remain valid and can be read; a request for
Reserve artwork at any ground table displays House Deco instead. No floor
height of the player, camera, or untrusted request grants the look.
Chip looks are visible to everyone; this policy changes poker bankroll,
thrown chips, payout chips and roulette slate stacks, not denominations or
wagers. The lobby host checks the booth location and rejects Reserve look
intents, including old clients. Offline uses the same policy. The existing
wire IDs, mask fields and packet size remain unchanged. Older hosts retain
their original prices and unlock behavior; use matching builds for complete
policy consistency. No real money or saved account entitlement.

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
