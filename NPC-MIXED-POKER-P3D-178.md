# P3D-178 mixed poker / NPC authority foundation (prototype)

This describes the second scoped local slice after the offline practice patrons. The developer-only NPF2 transport follow-up is documented in NPC-MIXED-STEAM-P3D-178.md. It
is not enabled in the game and does not alter the normal Steam protocol.
MixedPoker::Authority is a same-thread authority adapter for one four-stool
poker table, using the existing HostTable/Holdem rules, blind posting, legal
actions, away-hand reservation, disconnect folding and settlement.

Human authentication is an input from the future room router, using transport
slot + host-owned connection generation. NPC identity has a distinct kind,
ID and generation. Table-local participant indices are ONLY routing indices:
an NPC in local index 2 does not own transport slot 2. A real human with
transport slot 2 can occupy local index 3, and another human can spectate
without a table index. The mixed adapter directly references the existing
room human chip ledger through a narrow HostTable chip port and maintains
a separate NPC chip balance. It does not copy the human wallet, grant NPCs
cashier access, reset human accounts, or accept NPC decisions from guest
intents. Human seat claims require the existing host pose and range admission
to run first; the prototype's NPC claim checks the actual table's authored
seat reach. The NPC action policy uses its own hole cards and public board.
Disconnect tombstones are retained until the hand ends, and hand participant
mapping is distinct from the roster for a subsequently occupied stool.

The candidate wire uses standalone NPF1V and NPF1P envelopes (not the P3D
Steam dispatch magic). Mixed views carry a human recipient/generation,
current participant identities, dealt-hand identities, and the existing
Phase2 snapshot. A participant's snapshot does not disclose another
participant's hole cards except existing showdown rules. An independent
patron pose stream carries an NPC ID/generation and monotonically increasing
sequence; only host roster enrollment may authorize it. A seated pose
must match the authorized table/stool and authored seat anchor. No late
pose can resurrect a retired NPC.

## Required before activating a shared casino table

1. Reserve new versioned P3D message IDs and handshake feature/protocol
   bump for every participant; bind authenticated Steam connection generation
   and host-only roster/pose dispatch. Table requests must never include an
   untrusted NPC identity or internal participant index. Use the validated
   seat/pose ingress of the existing room. Mixed views go to all room
   humans, including unbound spectators.
2. Route ONE actual RoomPokerTables table through this adapter (no parallel
   duplicate authority for the same table). Existing cross-game shared
   wallet escrow/credit/seat checks, human bankroll reset policies, poker
   rewards and next-hand votes must use real human identities, not table
   indices. The adapter exposes a direct chip port and a checked external
   delta seam, but those are not registered with roulette/card games/slot
   machines/cashier or ticket rewards today. No NPC cashier or prize claim.
3. Extend the authenticated seat router to include explicit NPC occupants,
   keeping every physical stool exclusive even across queued leaves.
   Human-only invite slots remain exactly four. The prototype's
   session-generation bookkeeping is tested but not wired to real joins.
4. Render separate NPC instances using the existing shared immutable
   AvatarPreview meshes/rig and grey palette materials, keyed by NPC
   identity. Do not feed NPC frames into Net::Room or borrow player
   slots and colours. Use the authorized PoseReplica and independently
   retire its instance; integrate current/dealt identity mapping with
   OnlineTableView, pocket cards, action labels and trackers. Live
   multiplayer visual parity and real two-PC reconnect still unverified.
5. Integrate CAL-128 navigation through NpcPractice::Navigate. Bake and
   install the final matching world geometry/controller settings with a
   content fingerprint, store the expected fingerprint in the matching
   build manifest (not the cache's own claimed value), then load with
   NavMesh::load(path, expectedFingerprint). The current proof
   'authored-casino/casino.nav' fingerprint 0xe1af7a6c8174acdb is tied to
   the tested authored geometry/controller mask, not permission to reuse
   after furniture, shell, stairs or path settings change. Re-bake on
   geometry or settings changes. Wrap NavMesh::nearestPoint/findPath
   with world-foot coordinates. Check the start/end snap against the
   same controller support and current chair/prop collision list; sample
   every path edge at <=8 cm (including the end to the exact stool
   approach), then append exact approved approach only if clear. Reject
   stale fingerprints, blocked or disconnected paths and retry/replan
   without teleporting; don't route to the overlapping seated pose.
   The proof's walkable mask includes some fixed furniture but not all
   chair or dynamic-player blockers, so live path validation is mandatory.
6. Expand the single NPC prototype into independent persistent NPC
   inventory and health/loot, multiple games, full navigation and dynamic
   obstacle avoidance in separate slices. Do not use a human inventory
   proxy.

## Validation

tests/MixedPokerAuthority.cpp runs host + two guests + one NPC, spectator
fourth human, private/dealt identity codec, stale action rejection, direct
ledger conservation, away external credit, occupied stool denial, departure
mid-hand and same transport slot with a new authenticated generation,
host-only NPC decisions and independent pose roster/sequence validation.
The ordinary poker tests must remain green. The prototype is CPU-only,
not a claimed live multiplayer game or network message registration.
