# NPC live venue migration (experimental NPF9)

The opt-in mixed room uses one room-owned actor (101) and its generation,
wallet, pose, and life across the Poker 2 and Baccarat 2 authored venues. The
old separate Baccarat test patron (102) is not spawned in the game. Blackjack
2 retains its isolated actor (103). Ordinary non-NPC room compatibility is
unchanged; the opt-in extension requires NPF9 peers, because the authenticated
seat marker on Baccarat 2 now belongs to current actor 101 instead of a fixed
separate actor. No human peer is synthesized.

A matching baked navigation cache is required for cross-venue travel. Missing,
stale, or unwalkable cache routes fall back to the previous bounded Poker 2
patron without enabling the Baccarat marker. The host checks each travel step
against runtime support and collision and only claims a stool upon arrival at
the approved approach. It releases after settlement (or idle timeout when no
round started), never mid-hand. Neutral death clears physical occupation while
preserving unpaid escrow and suppresses movement until a new life is admitted.

Build with `POKER3D_NPC_NAV=ON` and the matched installed Caldera navigation
SDK, then use the existing cache build target and staging flow. The CPU
`NpcVenueCoordinator` fixture exercises room-owned wallet arbitration; the
windowless `--mixed-npc-steam-check` exercises the route and actual mixed
Steam transport when the matching baked cache is staged. `--steam-check`
remains the ordinary multiplayer regression.

## Expansion gate

The current proof does not enable a ten-patron public room. For future rollout,
a separate configurable actor roster (initial maximum 10) should own stable
IDs/generations and activity scheduling independently of the four human
network slots. Generalize the actor-addressed pose/seat marker, life,
account, venue policy, and avatar allocation before activating additional
patrons. Budget path requests, cache reusable routes, stagger activity choices
and replication, and profile busy 1/3/5/10-patron scenarios on host and guest:
p95/p99 frame time, path solve throughput, allocation, packet rate/bytes,
wrong-seat contention, entitlement/escrow and join/rejoin correctness. Increase
capacity only after the target frame/network budgets are measured. The current
fixed-authority trial remains limited to two active online actor visuals.
