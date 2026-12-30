# White House Slots V004 — unique interactive bonus gameplay (private source prototype)

No GPR/GDF, no native Steam/engine claim, no PC changes. Builds on exact V003 ZIP (SHA256 `5d7f309a15be2d958ef6df9a15a3218c6e74f6c32901a88e7ffe74504a392267`). The existing 33 cabinet placements and 13 profile mapping, base symbols, stake denominations and 1,000,000 virtual-chip ceiling are retained. Original 0x3E `SlotGame.h`, `SlotProfiles.inl`, wire and exact main remain unchanged. New mode is deliberately private offline/authority prototype, not silently used by current release. This package includes the original V003 base headers as reproducible fixtures; additive patch adds only the new experimental headers. No existing art replaced.

## Actual game modes

Six functional interaction families, 13 individually configured named bonuses; all four exact ordered triggering base-reel lines per machine are publicly spelled out in `Bonus::rules(machine)`. 4 of 216 equally likely base lines trigger a free feature (~1.85% per spin), only on lines which previously paid nothing, no double base payout or extra bets. Outcomes determined exclusively by host RNG; sealed rewards/positions already shuffled before input. No client payout or score. For the player, controls and odds are visible before/during feature. Results display actual virtual gross return (includes original stake) and net.

- Cherry Circuit: Circuit Lock — visible 1/2/3x tokens; lock one and freely respin other two independent uniform 0/1/2x cells.
- Neon Comet Reserve: Reserve Comet Lock — higher 1/2/4x token pool, same fair free respin.
- Gilt Heritage: Heritage Seals — four shuffled prizes 1/2/3/6x, choose one.
- Diamond Vault: Vault Keys — different volatility 0/1/3/8x, choose one pre-shuffled sealed vault.
- Mesa Mirage: Mirage Match — pick two of six shuffled paired tiles; match returns 2× token value, miss returns 1x; 1-in-5 match probability under random hidden second choice.
- Pearl Reef: Reef Pearls — pick two shells; matching 3× token value, miss 0x; same honest pair distribution.
- Emerald Chain: Chain Path — pick 2x certain, 1-in-2 4x or 1-in-3 6x; all same expectation.
- Copper Rail: Rail Junction — third route instead 1-in-4 8x; all same expectation.
- Neon Comet: Comet Boost — start 2x; bank or use up to two free fair double-or-zero draws.
- Ember Serpent: Serpent Ember — up to three boosts, max16x, no extra stake.
- Prism Orbit: Orbit Memory — preview two symbols from three types, then repeat sequence, correct 4x / otherwise 1x.
- Gilt Heritage Reserve: Royal Memory — two symbols from four types, correct 4x / otherwise1x.
- Diamond Vault Reserve: Grand Vault Recall — three symbols from four types, correct5x / otherwise1x.

Memory preview 3 sec then 20 sec choice window; all other features 20 sec choice time after spin. Timeout/leave/disconnect resolves by first legal choice (collect for collect/boost), preserves settlement on the same stable room identity. User can choose, bank or leave, no further stake. Default memory uses first legal symbol rather than disclosing/correcting the sequence. Gross amounts and game action labels are not real-money offers.

## Exact economy and authority

Adjusted a few base triple multipliers to account for extra bonus EV, preserving ascending payout ordering. The unchanged pattern precedence still applies to nontriggering base reels. All rates enumerated over 216 equiprobable lines plus mathematically exact conditional bonus returns. Range 88.54–95.83% expected virtual gross across these strategies/designs, not guarantees; memory lower range is uniform random guess and upper perfect performance, hold lower range chooses smallest token and upper largest; other choices equal expected return despite different distributions. Deliberate incorrect memory gives slightly lower; minimum 88.43% for Grand Vault. Conditional hold 3–5x / reserve3–6x; pick3x; match1.6x / reef1.2x; routes2x; boosts2x for every collect policy; random/perfect memory explicitly enumerated. Worst possible payout per machine preflighted against existing cap before any draw. Largest adjusted base multiplier 55x applies to a House-only cabinet; largest legal gross across all cabinets/stakes is 52x × 5,000 =260,000 chips. Bonus reserve is exact per-family maximum.

`SlotBonusHost.h` uses stable authenticated identity and monotonically verified connection generation, separate monotonically increasing seat/tx/round and client action sequences. Host-only clock, RNG and physical/game permission hook. Untrusted intents contain machine, round, seat, sequence, action and option/stake; each bonus choice additionally binds the exact observed host revision, rejecting stale new-sequence clicks from a prior stage; no payout/score/identity/time fields. One accepted spin transaction, no additional wagers. Regular payouts still atomically settle debit+gross before animation. For a triggered bonus the ledger contract atomically debits the stake and reserves maximum gross headroom at spin, settles final bonus exactly once by stable host identity/tx, even if departed; if settlement temporarily fails, machine remains settling/reserved and host retries; replacement connection cannot steal outcome. Shared transaction adapter MUST persist pending liability against the stable room identity, prevent other wallet/game mutations from consuming reserved headroom, and guarantee idempotent same-tx finish, including zero payout. These are prototype hooks, not integrated with native wallet. Global host-owner serialization plus mutex guards concurrent duplicate submissions. Observer cannot see unrevealed reels or live private bonus choices/pattern. Result discloses chosen outcome, match/door arrangement, or memory key/answer after completion; no manipulation by client.

## Integration blocker

V003 exact current60 main's original immediate-settlement `SlotGame::Host`, SlotWire0x3E and legacy display are untouched. New view/actions, hidden bonus state, stable identity/reservation and successor transport need explicit coordinated protocol (0x3F or later chosen by Jake alongside chess/Impossible). Never mix old/new builds or repurpose previous message values. Native host must map authenticated Steam identity+generation and integrate room wallet reservation/settlement transaction, physical claim/stand/disconnect, mutually exclusive gameplay, input/focus/modal ownership, current actual cabinet dynamic screen/render attach, rule-card pages, packet recipient validation and reconnect behavior. Offline opt-in can be wired first after current-release review; standard Steam remains disabled until coordination. None of those native behaviors claimed tested here. The proof is actual portable source UI/state, not a mock pretending to be native cabinet rendering. Native render/cabinet interaction and human comfort still need playtest.

## Evidence

`tests/SlotBonusTests.cpp`: g++ C++20 -O2 -pthread, warnings-as-errors except inherited V003 misleading-indentation warning; 494,168 assertions. 37,584 complete spins / 696 complete bonus interactions, every legal cabinet+stake+reel combination; all 33 existing placement design IDs matched; each family and variant conditional return enumeration; actual cap/insufficient/invalid action rejection, observer secrecy, stable rejoin/timeout/leave, transient wallet failure and retry, two simultaneous independent cabinet wallets, 32 concurrent duplicate final submits. Exact standalone source arithmetic and host fixture, not native wallet or Steam.

`review/BonusDemo.cpp`: independent actual host + actual seeded `Slots::draw` until a natural bonus occurs on every one of 13 designs, complete all bonus steps, final receipt; no force-trigger. 505 natural spins total and 13 completed bonus rounds (first observed trigger at spin 1–91). `actual-screens.psv` public source states and final results; two PNGs and display-paced silent MP4 rendered from those actual emitted states. Video is not 1x gameplay clock (screen dwell for readability), not native footage. No protected art/music used.

Package source fixtures from V003; reproduce authority test with actual source-tree include and GLM SDK:
```
g++ -std=c++20 -O2 -pthread -Wall -Wextra -Werror -Wno-misleading-indentation -Isrc -I/path/to/V003/src -I/path/to/SDK tests/SlotBonusTests.cpp -o /tmp/slot-bonus && /tmp/slot-bonus
g++ -std=c++20 -O2 -pthread -Wall -Wextra -Werror -Wno-misleading-indentation -Isrc review/BonusDemo.cpp -o /tmp/slot-demo && /tmp/slot-demo > review/actual-screens.psv 2> review/natural-gameplay.log
```
