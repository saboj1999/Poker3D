# Recovery V006 private host provision — Rev16 runtime

No private questions, answer indexes, fact masks or note text are compiled into
production binaries or committed by this change. The same executable may host
or join; only the actual host room (or genuine local solo authority) reads an
explicit absolute `POKER3D_RECOVERY_BANK` path. Missing, malformed, quota-invalid
or oversized data disables Recovery V006; it never falls back to synthetic or
legacy content. The public legacy test headers remain for standalone regression
only; production main explicitly selects the runtime branch.

Authorized private source archive remains outside Git. Extract locally on the
host into a restricted private folder, then convert the three ignored source
files with `tools/Provision-RecoveryV006.py --bank <RecoveryQuizBank.inl> --masks
<RecoveryQuizFactMasks.inl> --notes <RecoveryStudyNotes.inl> --out <absolute
host-only path outside checkout>`. This parser does not execute C++ or print
content; runtime semantic validation enforces exact 150-row quotas, distinct
printable choices, fact-mask rules, and bounded note pages. Output format is
`P3D_RECOVERY_V006\t1` followed by Q lines (level, correct, mercy, rare, domain,
lo/hi numeric mask, prompt, six choices, tab-delimited) and N lines (hex-encoded
printable ASCII/newline note page). Max file 512KiB; each note up to 2048 bytes.
Keep converted file and source archive in host-only storage; do not copy to
playtest ZIP, upload, Git, notes or guest machines. Set the env var in the
local host launcher only. The game sends individual current prompts, four
choices, only the requested note page outside a question, and terminal award
receipts to the authenticated recipient. It never sends answer keys/fact masks
or a complete bank. A participant may naturally capture their presented prompt
or study note; no claim is made against screen recording/collusion.

Normal tier gifts credit 100 fictional cash once per authenticated stable
identity for the room; quizzes credit computed fictional chips (100/500/1000
max) through the existing room ledger only while physically at the eligible
station and no game/escrow is active. Session nonce and exact sequence bind
requests to current socket identity; current question token/index gates
answers; duplicate/stale/wrong peer or reconnect packets cannot apply credit.
No active-answer correctness is revealed. No normal retry cooldown; explicit
Continue acknowledges a terminal receipt. Normal/Impossible activity gates
must be mutually exclusive in final composition. Packet IDs 44/45 retained;
final coordinated build compatibility fence supplied by integration coordinator.

Public synthetic-only test provision: run the same converter on
`tests/RecoveryV006SyntheticBank.inl`, `RecoveryV006SyntheticMasks.inl`, and
`RecoveryV006SyntheticNotes.inl`, to a new file outside Git. Run standalone
`tests/RecoveryV006Runtime.cpp` with its path, and `RecoveryV006RuntimeUi.cpp`.
For actual windowless local Steam router fixture, set `POKER3D_RECOVERY_TEST_BANK`
to the synthetic runtime file and invoke `--steam-check` (or the standalone
Steam check executable). Test refuses any bank not marked synthetic; no
private provision is required to validate secure transport/wallet/session.
