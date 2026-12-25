# Roulette results display handoff

The existing White-House-Roulette-v022-Developer.zip contains:
- caldera/assets/models/roulette/roulette-result-display-caldera.glb
- accessories-v001/roulette-accessory-placement.json (placement and pivot)
- companion/White-House-Roulette-Display-Pack-v001-Developer.zip (number atlas, tiles, blank surfaces, screen layouts)

Treat this as a presentation surface attached to a table instance. The table model should not
own or infer the wheel result. Read the authoritative newest-first recent pocket list for that
table and use it unchanged for late joins. Pocket 0 labels as "0"; pocket 37 labels as "00".
Render an empty history as idle with no selected number.

The supplied floor display mount is table-local [-0.98, 0, -1.12], +Y up and +Z guest-facing.
DYNAMIC_SCREEN is a named material, not a separate mesh node. Both faces use a full UV rectangle.
Keep the housing and materials untouched; update only that material's texture when the history
changes, using the supplied blank and number atlas. Honor Caldera's diffuse alpha specular mask
convention; do not sample it as transparency. Check wall and aisle clearance before mounting.

This slice stores and syncs result data and highlights the felt. It does not add or activate a
physical results display or distribute the developer asset pack.
