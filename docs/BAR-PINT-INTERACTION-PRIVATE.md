# #395 Main Bar interactive pint — private authority checkpoint

Base 83b62bd2e462f14748fe68f1c2607f82091798ef. This is a **CPU source
contract only**, not installed, no live input/render/network, no PR.
One room-shared glass replaces the existing *main* static prop only if the
future adapter can render a held vessel. The unchanged upstairs prop remains.
No casino funds, tickets, persistent inventory, purchases or player effects.

The current source loads assets/models/pint-glass/pint-shaker-wh.glb;
manifest SHA c8e2b9d8def12d02b2c43a04e65fc49fd303326f00f605c43cb5d1b71de86e84.
Do not substitute another model or silently duplicate the static one.
Main glass shell-local (.50,1.204,-37.35), world (4.50,1.204,-29.35).
Bank A origin (-2.25,1.066,-38.375), existing WH IPA label center x-.70,
y .598, z .0517. Exact approved PR35 runtime ZIP SHA
3e6af6cdc283b40f2a90dba7d0cb37170a30e6816ce4bc222804fe9e6f9e3fdb
contains bank A 31472 B, SHA e10ce25e1ecf67881076ed1cec3429a69a150ef640d708ba1dd67a5bb0334749.
Rear tap interaction only through the existing legal public Main Bar door,
never through the counter or at the Reserve cashier.

Proposed visible controls: target the existing glass to take it; while held,
target the one WH IPA tap to fill, then use/drink empties it; return the
empty/full glass at the same countertop. Room transient ownership means
another player sees "Glass in use". Closing/moving into a mode that cannot
carry it returns the vessel; no world throwing, no inventory duplication.
The future live adapter must consume held keyboard/mouse edges, enforce real
empty hand and standing/modal state, use the actual host-authoritative pose
and normalized aim (never trust remote coordinates), prevent conflicting item
interaction, and render the fill inside actual verified glass geometry.
Do not represent the synthetic CPU test as native interaction.

Source tests: 873 measured actual route+support samples through existing
Main Bar doorway, two peer shared pick/fill/drink/return, stale epoch/revision,
sequence/reconnect/slot generation, wrong-side/wrong-direction/other-holder,
already full/empty, and floor/scene/standing guards. Scope uses one existing
glass; a separate network and renderer integration requires later exact gate
with #56/#402 protocol chain. No protocol version changed.

## V002 source presentation proof
The previously approved developer ZIP was recovered exact SHA3027693dd58c6448dc61edc91b9888ad68c45dd0f948f53a12fe3c1af18c4125.
Its comparison-only v001 40944-byte shaker precisely matches current source
manifest; v002 59560-byte shaker SHA890823032ba4517fc779c4f65171d106eae5f37237b89788331e059e01d11331
is not the current manifest pin, so this candidate does not upgrade it.
No asset deployment from the baseline folder. The geometry proof is an offline
section of current existing asset (inner wall rings at y .012 and .142,
r .029/.0397). The proposed opaque liquid profile sits 0.7mm radially inside
on 1001 section samples, top at .125. Native alpha ordering and held pose
must still be tested. Source render contract yields either the existing
resting glass or one held glass, never both; proper fill and empty state
is reflected for all viewers, no local wallet or item reward. The review
figure is measured model plan + source route and section, not native footage.

## V003 private actual-source solo adapter
Opt-in only: POKER3D_ENABLE_BAR_PINT=1 with --casino-interior outside
Steam/network/title. Existing two glass placements remain when disabled.
The existing main glass object becomes the sole movable glass; the upper
Reserve glass stays static. No new asset or protocol, no wallet/item grant.
When facing the measured counter glass or tap, E takes/fills/returns
contextually. F empties a held full pint. Raw edges are polled before normal
gameplay routing, owned E/F stay consumed until release, and focus changes or
modal/seat/ground/inventory changes prevent stale actions. If the holder leaves
compatible ground-standing play or equips another item, the one glass is reset
to its original countertop without a reward. The native existing avatar carry
socket anchors the upright glass at its measured middle, with the liquid
profile following the same transform. The new amber mesh is transient and
inside the measured pinned v001 glass inner wall; no glass clone is made.
Actual transparent ordering, hand alignment, prompt visibility, source build
and walking interaction must be checked in the native SDK before release.
Online is deliberately disabled here; the original two-peer Room authority
is tested but no wire integration, remote aim validation or client replica
claims are made pending #56/#402 protocol decisions.

CPU verification: existing 873 physical approach/route samples and two-peer
authority/replay; new adapter fixture tests initial held input, one E action per
physical press across changing target, F drink, no duplicate on stale focus,
cursor/modal ownership, equip/seat/upper floor reconciliation, and 360 upright
palm poses. Not a native executable playtest.

## V004 readable prompt and exact liquid mesh
The isolated preview requires the existing HUD + sprite interface. Actual
shared HUD emits a centered walking prompt below normal reticle prompts with
a small-window font floor: 30 actual sprite states across six landscape and
portrait sizes, at least 12px glyphs, and cleanup verified. The original
single glass is moved rather than copied. The actual source liquid mesh
contains 192 clockwise nondegenerate triangles, including a closed bottom
1mm above the exact inner base. 44,352 triangle barycentric samples lie
inside the measured wall with >=0.69mm radial margin; the core route and
carry fixtures remain unchanged. No asset replacement. Native blending,
avatar hand attachment, complete native SDK compile and playable input
still require Jake's matching SDK. No network protocol change.

## V005 exact HUD visual correction
Actual source fallback atlas proof caught the text sitting too low in the
explicit panel: NeutralHud uses 24px horizontal and 22px vertical insets
for rule boxes. Corrected only the pint prompt box to account for those
insets. Fresh 30 Deco and 30 fallback source layouts verify every glyph
inside its actual backing with a 5px minimum margin, >=12px height and
full cleanup; normal/mesh/core code unchanged. Offline renderer confirmed
the exact current GLB logo, silhouette and complete source liquid shape.

## Current release replay (2026-12-28)
Exact d56adcfd242104b54aecbdca6239c8b54de5f65a; original V005 bundle SHA256
83572556a3b708b29f275647bbad09bdbcc5a19094b624d5b1b612ab77557940.
Clean replay, same actual mesh, same unique single-vessel control. Main static
pickup and runtime reach now source the same precise anchor `glassShell`, no
position change. Current bar body, 67 curated props, all upstairs mounts,
queue/layout and protocol 0x3D unchanged. Branded bank A actual source
anchor matches tap geometry within 0.01mm, current route 873 samples clear.
Actual Rev13 archive streamed independently for two target runtime entries:
40944-byte pint model SHA c8e2b9d8def12d02b2c43a04e65fc49fd303326f00f605c43cb5d1b71de86e84,
31472-byte bank A label SHA e10ce25e1ecf67881076ed1cec3429a69a150ef640d708ba1dd67a5bb0334749.
Both equal current source manifest. Actual pint mesh has 123 matching vertices
at each measured y/r inner ring (0.012/0.029 and 0.142/0.0397 metres), so
prior exact render and source-derived upright held/liquid preview remain valid.
Native transparency, hand attachment and player-view input NOT tested.
Five small MSVC CPU fixture executions pass: 873 route/support + two-peer
Room ownership and stale/reconnect denial, raw modal/focus/held inputs and
360 palm poses, 44,352 sampled 192-triangle liquid fill, both 30-state Deco
and fallback HUD fits. Actual current source witness passes and preserves
Recovery modal input fence and all seat/other-inventory checks. No new
runtime files, GDF or protocol revision. Ordinary Steam remains unchanged;
only offline --casino-interior with POKER3D_ENABLE_BAR_PINT=1 activates.
Host Room is two-peer testable but no authenticated Steam intent/state
transport; coordinate protocol at developer handoff before multiplayer.
## V007 casual interaction refinement
Owner requests more intuitive interaction. The actual glass and WH IPA tap
mounts, support geometry, native source liquid mesh and carry transform are
unchanged. A front-side attempt cannot physically reach the tap: the guest
lane is at least 1.84m horizontally from the actual tap and the accepted
reach is <1.65m. 3,534 current supported guest-side pose/ray samples deny
fill; do not fake access through the solid counter. Existing tested 873
sample path around the right end and through the real bar opening remains.
The entire path has actionable context: find/face glass, E pickup, empty
pint held plus route direction, bar opening and WH IPA label, E fill,
full state plus F drink, and E return at original counter. A full tap
reserves E but denies any duplicate fill; empty held pint reserves F but
does not change state. Simultaneous or held F during pickup is consumed
and cannot leak to unrelated gameplay. Existing input modal, standing,
other-held, away, player ownership and replay/reconnect guards survive.
Two actual text rows use measured source glyph width, moved lower than the
lowest normal center prompt; 80 layout states each in Deco and fallback
across 320x240 through 2560x1080 and portrait, min 12.8px glyph, no overlap
with the actual generic +145 design-pixel center notice, full cleanup.
Exact Rev13 HUD atlas and actual source sprite traces supplied for the
before/after review (not native screenshots). Current source entrypoint
witness, all 5 targeted MSVC executions, 360 held-palm poses and 44,352
liquid samples pass. Source-only offline opt-in unchanged; no fluid
animation, price, order, player effects, economy, protocol changes, live
Steam, native build, release, PR or GDF. Existing Rev13 owner build does
not automatically gain the feature without integrating/building this code.
## V008 restored V006 visual — current 1258d171 private replay
Owner chose V006 compact single-line labels and original 66%-viewport anchor.
Exact V006 HUD source blob recovered from archived bundle; restored normal
size appearance, with a measured narrow 320x240 neutral-atlas fallback only
shortening two long strings to preserve glyph readability. Existing V007 raw E/F
edge, focus, modal, simultaneous and repeated-press guards, physical reach and
ownership remain; full glass at tap shows Drink instead of a false Fill offer.
Seat escrow is seated-only, pint prompt standing-only; no new HUD overlap in
that mutually exclusive state. The only feature is offline E pickup/fill/return
and F drink; no live protocol, fluid simulation, effects or economics.

## V009 context priority only
Keep V006 ordinary panel, labels and 66% anchor. If a later actual E-context
label is published (pinball, slots, cat, dropped object, seat or service), the
passive carry label yields at draw time and returns as soon as the other action
is absent. Pint-specific target eligibility retains E priority (including full
tap rejection) and competing E hints are suppressed, matching existing input
fence. F drink behavior and all authority/route rules are unchanged. The new
shared HUD hook is opt-in, and ordinary HUD is unchanged when the pint label
is absent. Fallback narrow-size text remains as verified V008.


## Rev16 virtual multiplayer adapter (2026-12-30)

Replay on exact Rev15 release 4ff36ed, preserve the approved no-wallet,
single-transient-vessel scope. In matching native Steam rooms the main
glass is available automatically; the separate offline interior opt-in
remains. Reserve's separate static glass never moves. No new model or
texture is added, and no physical goods, sale, payout, persistent inventory,
player-health effect or bartender NPC is implemented.

Two new **ordinary room** message tags (50: intent, 51: recipient state)
are reserved in the coordinated successor Rev16 protocol. They do not
change the protocol by themselves. The existing reliable Steam table
router is the transport. The authenticated connection slot and Steam
identity bind a host-owned token; each intent has host room epoch,
recipient token, monotonically increasing sequence and exact state
revision. No client location, inventory identity, ownership or result
is accepted. The admitted feet/scene and current authoritative pose,
seat and ordinary occupied-hand checks constrain pickup/return/fill.
A directed request supplies only a normalized aim; its horizontal
heading must match admitted avatar yaw, and exact target geometry is
measured from the server's accepted eye. Drink is holder-only; modal
abandonment is holder-only and safely returns the glass even after a
state revision changed. Departure, an incompatible item, scene, floor,
or actual seat returns the single glass to the counter. Each recipient
gets only its own token and result; holder slot and fullness are public
cosmetic state. No Steam IDs are on the wire. Existing gameplay packet
families and item/currency paths are unchanged.

Local source fixture: four independent peer receipts, two competing
pickup requests, host pose/yaw and guest-front denial, exact tap fill,
drink, return, already full, foreign owner, stale/duplicate/foreign
token, malformed/truncated messages, reconnect and modal/item release.
Actual local Steam socket pair on existing hiddenCardHost/Client
(windowless; synthetic identity by design) verified accepted pose,
reliable bidirectional request, public holder state, recipient-scoped
ack, wrong direction/recipient refusal, departure token rollover,
duplicate and lifecycle release. Existing solo/adaptor tests, 3,534
front-side overreach denials, 873 actual route/support checks, 360
carry poses, 44,352 mesh samples, 48 HUD sprite cases across eight
viewports, 240 passive deferrals/960 priority states/480 restorations
and 16 unrelated/non-action cases all pass. Full current Windows
entrypoint MSVC /Zs parse passed with actual installed SDK headers;
no GUI launch or full application link in this isolated review.
This does not claim rendered two-PC validation or physical input QA.

Runtime requires only existing exact Rev15 pins, streamed and SHA-256
checked from verified package:
- assets/models/pint-glass/pint-shaker-wh.glb: 40,944 bytes,
  c8e2b9d8def12d02b2c43a04e65fc49fd303326f00f605c43cb5d1b71de86e84
- assets/models/bar-branding/main-bar-bank-A-caldera.glb: 31,472 bytes,
  e10ce25e1ecf67881076ed1cec3429a69a150ef640d708ba1dd67a5bb0334749

Keep the approved geometry and exact assets; test live rendered
hand/liquid placement and native pointer/modal behavior in a matching
two-PC Rev16 playtest. Do not enable a separate old online protocol.

