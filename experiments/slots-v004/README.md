# Slots V004 — isolated developer proposal, not runtime activation

Owner-reviewed V004 source archive SHA256 5a86d644e67e9645b58918e11e3a61c9e8f6501a84b072c79564a90208d0a5cc. This folder contains the actual approved bonus host, profile, public-screen adapter, exact V003 base fixture, and tests/demos, canonical LF, plus the explicit tiny correction below. It deliberately is NOT built by the game's CMakeLists; ordinary slots, main.cpp, wallet, Steam protocol 0x3E, packet IDs and graphics remain untouched. It changes no current game assets and activates nothing in ordinary multiplayer.

Build independently with CMake from the repository root. Point to the actual SDK's directory containing glm/glm.hpp:

```
cmake -S experiments/slots-v004 -B <separate-build-dir> -DPOKER3D_GLM_INCLUDE=<installed-Caldera-SDK-include>
cmake --build <separate-build-dir> --config Release
ctest --test-dir <separate-build-dir> -C Release --output-on-failure
```

The three explicit targets are `slot_bonus_tests` (complete deterministic authority), `slot_bonus_demo` (actual natural spins through all 13 named designs, source-state output), and `slot_bonus_step [cabinet 0..32]` (interactive terminal developer step-through, local fictional-chip sandbox). The step-through uses the actual bonus host and public-screen adapter, deterministic natural RNG, and a dedicated disposable ledger. It has manually stepped time, exposes terminal scrollback during memory preview, and is NOT native play, controller/cabinet rendering, or human-time balance testing. Start at cabinet 5 to reproduce a natural Prism Orbit bonus on the first spin.

## Hard integration gate

Do not include these headers from the ordinary Poker3D game translation unit: the isolated V003 base fixture has the same namespaces as the current slot module but different profile semantics. Ordinary 0x3E `SlotWire` only supports the legacy actions and immediate debit+credit state. V004 adds pending settlement, hidden choices, round revisions, preview and selected recipient state. Before native adoption, implement an independently tested stable authenticated identity/generation ledger reservation and idempotent pending settlement. Integrate physical claims, stand/disconnect, mutually exclusive wallet consumers, focus/modal ownership, actual display and selectable buttons. Coordinate a successor transport version with Jake; no opcode reuse, mixed-build behavior, or silent network change. Test both host and guest, real native rendering, physical input and current-release wallet coexistence. No claim of native functional completion.

Correction caught by independent developer step-through: completed memory result previously reported zero entered values because the result View only carried the count during Choosing. The isolated host now also exposes the final completed entry count in Result. No odds, game logic, wallet or packet changed. The upstream approved archive remains untouched; its normalized source manifest pins the exact pre-correction bytes.

Cloud verification uses direct C++20 g++ compilation (CMake is unavailable in that fixture):

```
g++ -std=c++20 -O2 -pthread -UNDEBUG -Iexperiments/slots-v004/src -I<SDK-include> experiments/slots-v004/tests/SlotBonusTests.cpp -o slot_bonus_tests
./slot_bonus_tests
g++ -std=c++20 -O2 -pthread -UNDEBUG -Iexperiments/slots-v004/src experiments/slots-v004/review/BonusStep.cpp -o slot_bonus_step
./slot_bonus_step 5
```

The CMake wrapper is provided for convenience but was not executed in the cloud; the direct compiler commands were.

See APPROVED-V004-README.md for the exact reviewed design, arithmetic and original source gates. The source manifest pins the approved files after canonical LF normalization; added standalone build/step wrapper has no production dependency.
