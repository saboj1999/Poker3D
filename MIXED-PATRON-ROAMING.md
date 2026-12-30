# Mixed Poker 2 patron roaming (NPF5 experiment)

Host opt-in (POKER3D_ENABLE_NPC_POKER=1) enrolls patron 101 life generation
1 without claiming a physical stool. A matched CAL-128 cache from the
normal POKER3D_NPC_NAV=ON build enables longer routes. The shorter direct
route uses the same live support/controller checks if the cache is absent.
No safe start means no NPC stool or avatar rather than a teleported seat.

Host chooses an approved radial approach from real table geometry, walks
incrementally with current static chair/fixture clearance, rechecks seat
availability and actual authority at arrival, and commits the normal
seated pose only after that claim. While a human is present or the table is
active the patron remains seated. Once the result is published and no
human remains, the authority releases the binding; the patron walks to a
short break and alternates a longer authored room excursion when routable,
then returns. Blocked edges retain the last valid foot position, and
contested stool admission replans with another eligible stool. This is not
full player/loose-prop avoidance.

NPF5 is an isolated opt-in branch protocol, ordinary P3D unchanged. NPF5R
is a host-only roster announcement; a pose alone cannot enroll a guest
replica. The existing NPF5P pose carries actual foot position, yaw,
animation and no table/stool while standing/walking. A seated pose requires
a matching authoritative view and actual authored anchor; the guest
observes only. Prior NPF1/2/3/4 peers cannot admit into this experiment.
The separate Baccarat NPF4 implementation should merge under one combined
NPF5 gate, not share mismatched standalone packages.

Current independent slice owns one stable patron identity and no life
transition. Lifecycle integration must disable movement while dead and use
the authority-issued replacement generation in roster/poses; no NPC
impersonates a Steam peer and no new currency/escrow path is introduced.
The ordinary human table and settlement remain untouched.

CPU fixture MixedPatronRoaming uses the real authored scene support,
chairs and baked cache. Steam opt-in socket fixture exercises actual
off-table/approach/seated guest pose publication, real human seat/actions,
private cards, shared ledger and post-result roaming. Native game window
and remote two-PC visual behavior remain untested by these headless checks.
