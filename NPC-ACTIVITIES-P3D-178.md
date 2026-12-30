# NPC activity/interaction contract (P3D-178 follow-up)

The NPC should use the same game-facing services that a human uses, not
separate fake actions. This slice introduces a small authority-owned activity
registry independent of rendering and transport. It is not a new wallet,
inventory, bar system or multiplayer protocol.

## Registering an activity

NpcActivities::Definition has a stable ID and optional exclusive lease.
Its callbacks are synchronous, non-reentrant and invoked by the local/host
authority using an authenticated Actor reference (player or patron, distinct
namespaces). The adapter supplies:

- availability, valid world foot approach, reach, and approach/active timeout;
- current eligibility (including service state and authoritative actor identity);
- arrival admission against the actual service interaction rule;
- the existing authoritative execute operation, returning accepted or rejected;
- cleanup for completion, cancellation, replacement, rejection or timeout
  (receives whether the action was committed).

The registry accepts at most one active ticket per actor, reserves exclusive
activities, validates path endpoint before taking a ticket, rechecks actor,
availability, approach and arrival before execute, and rejects another actor,
stale/duplicate tickets and repeated execute calls. A replacement is proven
routable before releasing the old ticket. The existing movement controller
validates incremental motion; callers must pass authoritative actual feet,
not client-claimed arrival. Registry does not itself prove obstacle clearance.
An active timeout of zero is deliberately unlimited (Poker hand).
Cleanup must be nonthrowing and service objects must outlive the registry;
call cancelAll/reset at scene/actor lifecycle boundaries. A cleanup callback
releases queue/seat/reservation state; it must not undo an already committed
authoritative purchase/settlement unless the existing domain operation
explicitly supports a real reversal.

## Current integration

Roster registers the real Poker 1 seat admission using PokerTableLayout::
acceptsClaim and live floor clearance, plus local break and optional lobby
break affordances. The registry is the gate to commit the sit pose; the
existing Hold'em authority still owns all hands and chips. Active hands
retain seats. The first NPC alternates long/local rests; other NPCs use
their local goals. Invalid or interrupted routes keep the last supported
position and retry after a bounded wait. Roster::registerBreakActivity lets
future one-shot services join a patron's rotating break plan without altering
movement or poker logic; availability/eligibility filter each attempted action.
The current roster immediately completes an accepted non-seat interaction,
then waits; longer activities (drink animation/use, minigame) need a future
schedule/active-state adapter rather than blocking until an animation ends.

## Future actual bar and other games

1. Implement the real human-facing bar purchase first: service point/queue,
   authoritative availability, price validation, wallet debit + inventory
   grant as one idempotent domain transaction, receipt, and current overflow
   behavior. Do not invent a second NPC balance or bypass its inventory.
2. Factor that purchase operation so both normal player interaction and the
   NPC's Definition::execute call it with an authority-resolved actor. Keep
   access/range, eligibility, stock, price, and ownership checks inside the
   same operation. Register the NPC entry only when the real service exists.
   Its approach is a valid public counter/queue target, not inside a cabinet.
3. Register other tables by stable table/seat ID, sharing existing admission,
   game action, turn and settlement services. Availability reflects open seat,
   table phase, actor inventory/currency eligibility and actual room navigation.
   Keep ownership until domain settlement permits exit. Chess may have no
   active timeout; Blackjack retains its domain auto-stand rather than a
   generic scheduler inventing a result.
4. Multiplayer uses host-resolved stable NPC identities and its existing
   authoritative transport; no NPC simulates a Steam human peer. Lifecycle
   should cancel activity/lease on death, disablement, level transition or
   departure and release reservations exactly once. Revalidate the graph or
   live route when geometry changes.

Tests: NpcActivities verifies a synthetic shared service purchase across
human/patron identities, denial, busy, bad arrival, duplicate, cancellation,
timeout, replacement, and authoritative rejection. NpcPractice/NpcNavRuntime
also add an extra one-shot service via the actual roster, exercising real
movement, arrival, schedule and unchanged Hold'em ledger. Synthetic service
uses in-memory test counters only; no live drink purchase implementation or
production online NPC behavior is claimed.

Future gameplay initialization calls HoldemPlay::registerPracticeActivity to expose an actual one-shot service to eligible solo patrons. A throwing domain callback consumes its action ticket and propagates the error; the domain must ensure atomic/idempotent settlement.
