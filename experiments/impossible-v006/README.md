# Impossible V006 — standalone developer proposal (no production activation)

This is deliberately separate from Poker3D's normal quiz, production CMake, native renderer, game wallet, and Steam protocol 0x3E. It adds no production source or asset changes. Current release60eabe8 does not have the trusted chip credit helper; the independently tested Normal V006 candidate does, but that must be integrated and authenticated by Jake first. **Do not treat this proposal as playable in the native release.**

The approved Impossible authority and public controller are retained, with two independent boundary hardenings: empty or whitespace-only text is rejected before advancing an attempt (and UI submit stays disabled), and study notes require physically clear/standing no-escrow access as well as the existing station and no-other-recovery fences. Wealth or independent Impossible cooldown never locks note reading. Active questions always close the notebook. The existing 240-second host deadline, independent 300-second failed attempt lock, 8 MC then 2 typed, exact perfect-only 5,000 fictional-chip award, one-time receipt presentation, no score/hints/progress, and normal mode independence remain unchanged. Typed numeric/date/code matching stays exact; bounded unique-word typo handling and exclusions retained. No network packet/schema change.

## Public-safe checkout

This directory contains synthetic fixtures **only**. It does not contain real questions, answers, actual new White House stories, or the actual notebook. The approved upstream synthetic fixture included specific lore names/dates; those sample literals are replaced with invented unrelated examples, and the generic founder visual renderer label is non-specific. All original assertions continue to pass. No bank or notes should be added to this (public) repo or guest-facing build. Exact private source is provisioned only by the owner to an authorized developer.

Standalone CMake wrapper (not connected to the game's root):
```
cmake -S experiments/impossible-v006 -B <separate-build-dir>
cmake --build <separate-build-dir> --config Release
ctest --test-dir <separate-build-dir> -C Release --output-on-failure
```
The targets are `impossible_synthetic`, `impossible_boundaries`, `impossible_step`, `impossible_ui_preview` and `impossible_celebration`. All compile independently; the step runner uses synthetic questions, local disposable virtual wallet, manually stepped time and synthetic notes by default. No production player data. Use `begin`, `choose N`, `type TEXT`, `submit`, `notes`, `next`, `prev`, `return`, `tick N`, `cancel`, `wealth N`, `quit`. `wealth` command changes only sandbox state, unavailable during an attempt. This is a test tool, not native game UI.

Cloud verification used direct C++20 compilation (CMake not installed in cloud):
```
g++ -std=c++20 -O2 -pthread -UNDEBUG -Iexperiments/impossible-v006/src experiments/impossible-v006/tests/ImpossibleTests.cpp -o impossible_synthetic
./impossible_synthetic
g++ -std=c++20 -O2 -pthread -UNDEBUG -Iexperiments/impossible-v006/src experiments/impossible-v006/review/ImpossibleStep.cpp -o impossible_step
python experiments/impossible-v006/tests/step_smoke.py ./impossible_step
```

## Optional strictly private provisioning

The owner may separately authorize delivery of the exact private host-only bank header and editorial JSON. Keep both in a private directory outside the public repository and the guest binary. The CMake optional `-DIMPOSSIBLE_PRIVATE_BANK_DIR=<private directory>` builds only a developer production-audit executable. The file must be named `RecoveryImpossibleBank.private.h`; the same directory may contain editorial JSON for independent count/import checks. Never ship that audit executable, raw bank, generated header or unredacted results. The source importer is available for authorized private use. Exact expected SHA256:
- Private generated header: f870d5622761fcebf77a8130c70359dde261ae8bcc2c1e11215b042053f3112b
- Raw editorial bank: 1c7a5c56a7ee84de8469b8028e333391a70dde3196ce09b6db73481bc21a27fd

To test note page navigation with approved real in-game notebook material, separately provision `RecoveryStudyNotes.inl` outside the repository and pass `-DIMPOSSIBLE_PUBLIC_NOTES_DIR=<private approved notes directory>`. Without it, the standalone remains synthetic; no actual questions or note bodies are required. The independent developer replay privately exercised the exact 148-page V006 notebook from the normal candidate. This new archive is intended to be read by players inside the game, not published as a source answer resource. Actual native notebook renderer/placement/input integration remains separate.

Optional actual wallet helper compatibility probe:
```
g++ -std=c++20 -O2 -Iexperiments/impossible-v006/src -I<normal-source-tree>/src -I<Caldera-SDK-include> experiments/impossible-v006/tests/WalletBridgeProbe.cpp -o wallet_bridge
./wallet_bridge
```
The ordinary current release correctly reports HOLD; exact authenticated coordinated normal source candidate passes the actual host-room and solo external-wallet bridge.

## Authoritative native integration gate

Coordinate one successor protocol with Jake for typed intents (bounded 1–96 printable ASCII, not blank; prompt/attempt token, auth connection), private per-recipient snapshots, labels, cooldown, receipt and notes navigation. No silent bump, opcode reuse, or mixed build. Keep server bank separate from guest builds; ordinary P2P packaging cannot protect a host bank if it is compiled into every guest binary. Integrate actual host monotonic clock, one shared lease across modes, station/other-game wallet and escrow validation, trusted exact-5000 chip callback, typed focus/paste/IME/release fence, existing approved note renderer and generated receipt-only celebration. Validate actual native host+guest, no duplicate wallet updates, no active-question notes or answer leak, and ordinary modes unaffected. No actual wallet or production changes made here. No public deployment, native build, or live Steam claim.

APPROVED-V006-README.md and upstream manifest pin original exact public-source baseline; sanitization and guard changes are explicit. Candidate manifest pins the final source. Independent test receipt has no real questions or key contents.
