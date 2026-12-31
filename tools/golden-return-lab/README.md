# Golden Return V012 — private provision / developer-only laboratory
This opt-in standalone target does NOT activate a cabinet in the casino, alter assets, add Steam protocol, register a native physics integration or allow wagers. The normal game build is unchanged. The actual selected solver and geometry are in the separate exact owner-authorized private provision; no private art or coordinates are in this public source. The target fails closed with missing or byte-changed provision, before creating the test score store.

Unpack the separately delivered **Golden Return V012 PRIVATE ART/GEOMETRY** and **PRIVATE SOLVER** archives into the same private provision directory (outside the public repo). The art archive has 128 pinned paths and manifest, the solver archive has one additional exact pinned header. The CMake configure step validates every byte/hash and emits a private build-only asset gate; the executable re-verifies every provision file on startup. Never commit either private provision or the generated build directory to the public repository.

From the repository root:
```
cmake -S tools/golden-return-lab -B build-golden-return-lab -DWH_ENABLE_GOLDEN_RETURN_LAB=ON -DWH_GOLDEN_PRIVATE_ROOT=/absolute/private/provision
cmake --build build-golden-return-lab --config Release
build-golden-return-lab/GoldenReturnLab --developer-lab /absolute/private/provision /absolute/test-score-data 17213
```
Windows executable may be under the build Release folder. Cloud direct C++20 build/fixture supplied separately, not a native Caldera/Steam build. Commands on stdin:
- `charge 240` holds half of one-second charge (max 480 ticks, accumulates), `release` starts current ball; no position or score setters.
- `step 8 1 0` advances 8 actual 480Hz frames with left pressed, right released; choose each control as 0 or 1. `status` reads state. Step up to 480 frames per call. The external operator owns timing; there is no automatic paddle policy in the player adapter.
- Three genuine center drains complete a game. Side loss, stall, invalid terminal state, or abandoned game fails closed; no made-up drain or score. Inherited weak-launch same-ball return mechanism remains the selected physical solver behavior.
- `finish` submits only the completed authoritative score to the existing ArcadeHighScores API; `initials GRV` saves three valid initials on a qualifying result; `leaderboard` reads the solo developer board; `quit` leaves. Rules2 is separate from historical rules1; physical data store is **Test lane**, explicitly not the live leaderboard or any money/chip/ticket ledger. Repeated finish is idempotent, repeated claim denied.
- This is an interactive portable source lab. The final selected V012 wider cabinet, private exact geometry and 3D track must still be imported into a native developer build with real placement, camera/controls, host/guest authority, native physical contact and human playtest. No native or multiplayer claim.
