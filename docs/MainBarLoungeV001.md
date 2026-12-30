# Main bar lounge V001 (PR #76)

The runtime model required by the reviewed placement is
`assets/models/lounge-tables/cocktail-table-static.glb` (floor pivot,
authored bounding proxy +/-0.310 m in XZ, Y 0..1.0155 m).
The PR publishes no GLB digest and no named archive. The matching private
asset must be provided/verified separately; no replacement mesh should
be substituted.

The default build has no lounge visual objects, blocking footprints, or
new path restrictions. `POKER3D_MAIN_BAR_LOUNGE=ON` enables the separately
provisioned offline-only preview and causes a separate nav fingerprint.
Steam builds reject this setting until a coordinated feature identity and
exact asset validation are implemented. The runtime refuses missing models
rather than leaving phantom colliders. Existing VIP seats are reused as
scenery only, with no player seat/game ID.

`tests/MainBarLoungePlacement.cpp` is a source-only MSVC CPU fixture:
compile with and without `POKER3D_MAIN_BAR_LOUNGE=1`. It checks exact
eight authored props, 20 proxies, four tables, 85,293 sampled footprint
points, eight explicit swept crossings, and 18,588 valid clear-route
steps in each mode. No native rendering or asset-geometry claim applies
until the actual table GLB is received.
