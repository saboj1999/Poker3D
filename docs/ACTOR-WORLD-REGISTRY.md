# Local actor world registry

The game registry exposes fictional actors' stable domain/ID, current life
generation, inventory owner ID, local room authority status, scene, feet
position, and existing analytical player collider guide. The registry is
a state catalog, not a physics engine or targeting system. It has no item
rules, ray calculation, collision solver or hit-selection logic.

The real offline health-event receiver refreshes the human and all practice
patrons from authoritative state, resolves exact current-life addresses,
and accepts only locally owned live recipients with a newer health
revision. A successful neutral death clears the live collider guide and
runs the established one-time lifecycle transaction. A successful local
human respawn advances its local life generation; NPC respawn retains ID,
advances generation and clears that life revision. Remote replicas can be
cataloged but cannot receive authority-only health updates.

Existing Steam human notifications are still translated at the legacy
human adapter, not reinterpreted as NPC IDs, because that protocol lacks
actor-life addressing. Existing local human gameplay health notifications
use the same registry path. The developer neutral patron fixture is still
the only existing producer of NPC-addressed events; the current repository
has no ordinary neutral environment or generic game actor health producer.
The existing ordinary gameplay producers are item-specific/human-only and
were deliberately left unchanged. A future generic actor authority must
emit an ActorHealth::Event with a stable current-life address, rather than
using a peer slot as a recipient. This change does not claim normal gameplay
NPC damage or network NPC health is implemented.
