# White House approved Cards v004
This optional local artist overlay is cosmetic only. No changed rules, hand ranking, game wire, chip balances, unlocks, layout, or card motion. The six current **ground-floor** stations have stable distinct regular decks:

| Station | Approved deck |
| --- | --- |
| Poker 1 | A Classic Vegas |
| Poker 2 | C Presidential Jumbo |
| Blackjack 1 | E Casino lattice red |
| Blackjack 2 | F Casino lattice blue |
| Baccarat 1 | I Forest Club |
| Baccarat 2 | J Charcoal Club |

The six approved Reserve decks (B,D,G,H,K,L) are present in the catalogue for a future actual high-limit station; none are assigned to today's non-playable upstairs preview props. No customization UI is added. Existing dealer/small blind/big blind markers deliberately retain the original atlas and UVs. Both solo and online rendering resolve a complete matching family, and static dealer wells use the matching back and standalone Ace. A missing optional file or invalid texture load falls back to the complete original family.

## Artist overlay
Use the separately supplied exact `White-House-Card-Decks-v004-Runtime-Overlay.zip` (approved source ZIP SHA256 6c7fa1fe0e460f288ec4b1f5fe2aaf72ec4b36d0b9162d20c8fc18a226a1ebc5); overlay manifest and its 48 exact runtime PNGs are external, matching `tools/CardDecksV004RuntimeAssets.json`. No PNGs need conversion; Caldera alpha22 is a matte/specular mask, not card transparency.

Install the overlay into the source checkout before building (CMake copies assets), or into the already built Release directory. Original shared PNGs stay untouched. First run a dry run; then apply.

```
python tools/Install-CardDecksV004.py <overlay.zip> <Poker3D checkout or Release directory>
python tools/Install-CardDecksV004.py <overlay.zip> <Poker3D checkout or Release directory> --apply
```

To include optional cards in a private playtest, pass `-IncludeCardDecksV004` to the standard `tools/New-PlaytestZip.ps1` script. That explicit flag requires exact 48 file hashes, the matching source build marker, and the same hashes after archive creation. Without the flag the existing packaging excludes optional card families. Other package flags remain independent.

## Test
Run `g++ -std=c++20 tests/CardDecks.cpp -o card-decks-test` then the resulting executable (or equivalent MSVC /std:c++20); source-independent CPU test for six regular + six reserved identities, all paths, full-family fallback and hard failure when fallback invalid. Native SDK validation still required: actual Poker 1/2, BJ 1/2 and Baccarat 1/2 face/back while dealing, flipping and collecting, observer hidden-card privacy, poker role markers, static dealer wells, solo and online, and no unexpected material alias or texture Alpha changes. Package with and without the flag. Do not claim a native playtest from the CPU proof.
