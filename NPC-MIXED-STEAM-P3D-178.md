# P3D-178 mixed Steam transport slice (developer-only)

The tested NPF2 transport is now registered with the existing SteamRoom
admission, reliable send/receive and authenticated dispatch path, only in
the explicit non-graphical '--mixed-npc-steam-check' fixture. It is NOT a
normal host/join option, a casino table toggle, or an NPC implementation
available to distributed players. Default human-only rooms retain their
existing P3D protocol and reject/ignore experimental message families.

## Protocol

* NPF2H hello requires the matching experimental version and slot-feature
  setting. NPF2A assignment is the matching host response, with its
  authenticated transport slot and host-generated connection generation.
  Human-only P3D and old NPF1 clients are denied before admission. An NPF2
  guest refuses a legacy assignment; no fallback to old/new mixed peers.
* NPF2I intent carries generation, monotonic command sequence, kind and
  applicable stool or poker action revision. No untrusted peer identity,
  internal participant index, NPC identity, amount of wallet settlement or
  claimed pose is present. The transport rejects sequence replays and prior
  generations before handing the command to the sole table authority.
  The normal authenticated movement checkpoint supplies the host's pose.
  Claim still checks the actual authored table approach, physical occupant
  exclusivity and dealt-seat reservation. Action still checks core revision,
  actor, seat and legal move. Host-only NPC decision invokes same rules.
* NPF2V view carries independent participant/dealt identity maps, actual
  physical stool per participant, private queued-leave status and legacy
  core snapshot. A standing participant can retain a hand reservation and
  receive settlement but not act or see private cards until a valid reseat.
  NPF2W per-recipient wallet carries actual room cash/chips and receipt,
  bound to human identity generation and host publication sequence. It is
  not a separate purse; no ticket grants or NPC cashier endpoints are added.
* NPF2P pose is separate from the human Net::Room; guest replica authorizes
  the NPC ID from the authentic host view, rejects stale generation/sequence,
  and verifies seated coordinates against the actual authorized stool.
  The fixture demonstrates one seated NPC stream, not a complete roaming
  multiplayer entity roster. Independent renderer instances remain pending.

The test uses the SDK's actual local SteamNetworkingSockets pairs and the
same SteamRoom pump, not simulated byte delivery. It registers no P2P
listener, performs no remote invitation or account action and creates no
game window. On socket close it observes the actual terminal Steam
connection state and passes that state to the existing peer-departure
handler (socket pairs don't register P2P callbacks). A reconnect gets a
new host-managed generation; old intents remain rejected.

## Run and evidence

From the matching Steam-enabled game Release directory, with Steam started:
  Poker3D.exe --mixed-npc-steam-check

The ordinary human-only transport regression remains:
  Poker3D.exe --steam-check

The fixture exercises host + two guests + independently identified NPC and
a late third guest as spectator; 16 legal poker actions, 4 exclusive NPC
turns, 25 per-recipient state/pose/wallet publications, private cards,
occupied/out-of-range claim denial, forged host packet and legacy seat
request rejection, duplicate/malformed/stale traffic, away credit and
reseat, queued leave, 5,045 chip conservation (5,000 starting + 45
external credit), recipient replay rejection, real disconnect/reconnect and
late view remains associated with correct dealt identity. The separate
tests/MixedPokerSteamStandalone.cpp invokes the exact same fixture for
independent SDK iteration.

## Still required for a live casino opt-in table

See NPC-MIXED-POKER-P3D-178.md for the identity and CAL-128 navigation plan.
The next bounded integration must deliberately expose an opt-in host and
matching join path with reciprocal protocol selection, reserve a single
actual table under one authority (not run duplicate HostTable and
MixedPoker authority), route all ordinary other-table/game/service messages
through the existing P3D dispatch paths, and bind the actual room-wide
wallet escrow, ticket rewards and human departure/reset policy. Current
mixed mode consumes non-pose messages for the isolated fixture, so it must
not be enabled in the casino as-is. The public/default Steam constructor
does not select it.

Adapt the existing Steam seat router so mixed NPC seats and human claims
are mutually exclusive, and all leave/respawn/disconnect checks operate on
physical/dealt identities. Existing poker HUD/action/tracker and card
renderer require participant-ID to transport-ID translation; never use
local table indices as Steam peer numbers. Implement independent NPC
avatar instances from shared rig meshes/materials keyed by NPC identity,
with host-authorized lifecycle/pose state and rendering separate from the
four-player Net::Room. Route CAL-128 baked world support paths via the
existing navigation callback; preserve validated endpoint and no-teleport
rules. Native rendered host+guest test, true remote Steam reconnect and
normal game UI are not yet verified. NPC inventory/loot/death, additional
games and full-casino roaming remain separate P3D-178 scope.
