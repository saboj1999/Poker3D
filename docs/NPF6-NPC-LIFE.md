# NPF6 mixed Poker2 patron lifecycle trial

NPF6 is an explicit experimental room gate; all mixed participants need
the same version. Ordinary P3D rooms and the Baccarat2 fixed patron marker
are unchanged. Poker2 roaming patron 101 is the sole activated life actor.
The host binds OnlineNpcLife to the real room mixed table, shared
PrizeSession inventory and current room inventory epoch. New NPF6L
public life snapshots carry only room revision, stable patron ID/current
generation, health, feet and live/dead state. The host sends a life state
before live roster/pose, and dead actors produce neither seat claims nor
live poses. Authorized guest life replicas reject previous lives, stale
revision, and same-life revival; a new live generation may enroll its
own pose. The existing per-avatar sampled-floor articulation is used on
the independent grey patron model, with generation cleanup on respawn.

Developer test trigger: opt in to the mixed room as before with
POKER3D_ENABLE_NPC_POKER=1; on host only, additionally set
POKER3D_NPC_LIFECYCLE_DEV=1 and use Ctrl+Shift+4 while inside. This emits
the neutral authority health event, not a weapon or item action. A seated
patron moves to its previously validated approach before the fall. After
twenty simulation seconds and the old hand's published settlement, a
supported and human-clear rest point allows the same ID/new generation
to return. Remaining inventory and bankroll survive the transition.

No ordinary NPC-targeted gameplay health source exists. The existing
NPC loot authority/atomic transfer is tested independently, but NPF6
does not yet carry a corpse interaction offer or authorized pickup intent,
and the NPC corpse cannot be looted with ordinary online E in this slice.
No weapon mechanics, human damage routing, public room protocol, or
Baccarat NPC health have been modified. Rendered death and physically
controlled input remain subject to a user-authorized playtest.
