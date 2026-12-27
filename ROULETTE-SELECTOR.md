# White House roulette selector standalone item draft

Base `release/v0.1.0` at `535e53b62ec34ba8a10146d1fd6626a0fbee829f`.
The nine exact denominations are 1, 5, 10, 25, 50, 100, 500, 1000 and 5000. The 5000 ceiling applies to a single chip, **not a combined wager**. Existing 128-action and integer/authority limits remain. Preserves the release’s full 128-action stacks per player, using four-bit codes 1–9 and explicit layer count. Reliable packet ceiling remains 1,684 bytes; conservative bound is fixed payload + 3 bytes per occupied stack + 256 packed bytes + header. Existing reliable extended-state host/guest path uses the shared exact bound; client intents remain below 512 bytes. Protocol 0x2C → 0x2E (standalone selector review; 0x1E remains reserved to the separate Interior lineage) rejects old codecs; when combining with the separately version-bumped Interior branch, coordinate one new shared protocol version so mismatched builds cannot connect. Generic poker chip code/art remains unchanged. Roulette keeps release chip-look families for values 1–100 if selected; high values use exact approved B Deco art. Standard roulette uses approved selector art. any combined Poker Phase2 snapshot changes share the final version.

The native refined HUD offers nine bottom-center cells. Click within the band, including gaps or disabled cells, consumes the click without placing on the felt; Up/Down cycles affordable values, B/Esc/Backspace semantics retained. A selected denomination stays selected if funds change; no local debit occurs on selection. Wager clicks require open phase, confirmed spendable wallet, no pending online command, and host validation. A conservative min of current wallet and latest station receipt avoids stale optimistic affordability, never changes the wallet ledger. The visual row uses approved UI review-derived crop sprites; the **physical** stack uses exact original B Deco v003 approved 512x512 face and 512x32 side PNGs, including plum/amber/rose for 500/1000/5000. The separate filenames avoid overwriting the existing poker chip family.

## Private runtime requirements

Do not commit any raw art. Use the exact authorized chip v003 and roulette selector v001 review archives (full checksums in `tools/RouletteSelectorAssets.json`), then:

```
python tools/StageRouletteSelectorAssets.py --physical <White-House-Chips-v003-Developer.zip> --ui <White-House-Roulette-Chip-Selector-v001-REVIEW.zip> --output <private-overlay>
```

Install into an already-built, separate authorized release runtime after normal release assets:

```
./tools/Install-RouletteSelectorAssets.ps1 -AuthorizedOverlayRoot <private-overlay> -GameRoot <built-runtime>
./tools/New-PlaytestZip.ps1 -ReleaseDir <built-runtime> -RouletteSelector -TitleMenu -ArchivePath <private-zip>
```

The 27 texture PNGs total 940,946 bytes, exact private SHA checks before install/packages, original baseline allowlist unchanged, archive hashes verified. Feature marker rejects packaging without the flag. Preview crop sprites are UI only; never use them as the physical chip faces. No GDF or public push. Combined UI + Interior merges must integrate both packaging flags and their exact manifests, rather than drop an overlay.

## Static checks and release gate

Native source-only tests: RouletteSelector, RouletteWire, RouletteRoundTimer, RouletteHistory, RouletteSeatSwitch, RouletteInventoryInput, RouletteMultiTable, RouletteRoomLedger, PokerWire, SteamLobby, Holdem. New selector tests cover 9 indices, invalid values, 12 mixed layers and 128 full-stack actions, bounded packets, no holes, old/truncated packets, authority/overflow/stakes/undo/cancel/payout, responsive hit areas and locked/low/pending states. Focused tests on updated release pass; native renderer and full Playtest SDK not exercised. Existing timer fixture corrected for exact first accepted bet deadline and permitted wager amount; legacy room ledger's formerly-invalid code 7 now legitimately denotes 500.

No matched SDK or game build/runtime launch was performed. Before merge, build only Poker3D against matching Caldera SDK, install approved assets, run native 720p/1080p/HiDPI and mouse/keyboard smoke with all nine physical stacks, wallet/pending, closed/inventory/away and matching multiplayer peers, and verify actual private ZIP/extracted launch. This draft is not a completed live playtest.

## Wallet and click-zone correction

Existing shared chip representation is 1,000,000 (CashierWire and Phase2), not a wager ceiling. Each admitted roulette wager checks available chips after debit plus gross possible returns of every unresolved bet on both roulette tables, and existing signed ticket headroom. The conservative gross sum releases at least the stake for any undo, so cancellation and independent settlement order are safe. A 900,000 balance cannot reserve a straight-up 5,000 stake whose potential return pushes it to 1,075,000; a 825,000 balance can win exactly 1,000,000. A 5,000 denomination and totals above 5,000 remain fully usable where representable. A denied intent advances normal acknowledgement, with no debit; the hover status explains the cap from confirmed balances, while host authority checks independently. Atomic batch applies all eligible room credits before publishing the result; never clamp winnings. Outstanding roulette bets prevent new cashier, poker and card table admission; unresolved card stakes likewise prevent roulette sit. No unrelated economy cap changes for existing poker/card payouts; their own near-limit admission policies are separately preexisting risks.

Compact 78-scaled-pixel row starts at h−232*s and ends before the control area. Hovered felt detail occupies existing status header rather than a floating overlay across betting zones. Non-sprite fallback is keyboard-only and has no mouse interception. Existing CameraCoverage fixture and actual contrast smoke assert full projected polygons above the selector, including HiDPI and narrow aspect; cloud has no matching Caldera/GLM build, so actual rendering and those native tests remain gated. Added RouletteWalletBoundary fixture tests cap overflow denial, two-table settlement ordering, refunds, host atomic failure and exact cashier/poker codec roundtrip.

Inherited legacy non-roulette gameplay may produce a chip wallet above the existing 1M CashierWire / Phase2 domain. Roulette permits read-only observation of the actual signed-int wallet amount so sit/deny/stand acknowledgements still arrive; only the seated roulette HUD temporarily displays the exact over-cap station value. No ledger overwrite, clamping, or new wager is permitted. Other players' refunds ignore unstaked observers. The inherited inability of CashierWire / Phase2 to represent over-cap balances remains a distinct existing economy issue, not concealed by raising their limits.

## Readable selector controls

Actual refined keycaps use individual UP/DOWN/LMB/BACKSPACE/B/ESC faces centered on exact Deco glyph metrics, separate concise action labels, and no overlap with chip icons. At compact 640x480 and 720p use UP/DN/BKSP and independent control scale; tested minimum 12 physical-pixel key legends with no clipping, while full captions remain at larger resolutions. The selector row uses original approved icons; no added private art in Git.

The standalone selector-only review includes no poker showdown/inventory/wayfinding, no preview-only Steam OFF CMake guard, and no public outcome aggregation. The separate outcome review stacks on this exact item. Do not merge, publish or open a GPR until owner explicitly approves exact list and matching-SDK native interactive visual inspection is passed.

Release 535e catch-up preserves native slots, settings, five jukeboxes, ChipLook Msg30 and slot Msg32/33/Hello flag. To run a labelled combined selector draft, reinstall the exact unchanged 255 slot-runtime files using the updated installer: marker protocol line 0x2E. Both -IncludeSlotsV007 and -RouletteSelector are required for a combined private package; source-only QA, no claim of rerunning Jake’s native fixture.
