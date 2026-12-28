# Poker: Ready for next hand (#376)

The completed result remains visible. At the online table, the host opens
optional readiness after three seconds observed in the completed phase.
A seated, funded player may press N once. The action row shows the number
of eligible players ready, and the normal remaining countdown. A player
cannot vote while standing, on another table, during the hand, or from
the informational tracker. The existing solo N action is unchanged.

Only the host's current authenticated seat membership and completed hand
ID/roster epoch count. Changing an eligible member (leave, disconnect,
reseating, newly eligible player) invalidates that table's votes; nobody
is automatically dealt because another player leaves. The host's normal
frame updates resolve queued departures and pending wallet reservations
before dealing. Unanimous readiness advances early; without unanimity
the original 15-second/5-second full-room timer remains. No betting,
payouts or balance changes are made by a readiness request itself.

Two additive, optional, bounded packets (34 request / 35 status) use the
existing protocol envelope. The original phase-2 action and snapshot
packet lengths, fields, message IDs and magic remain byte-compatible.
Earlier builds ignore the unknown optional packets; they cannot vote,
so the countdown remains the fallback. Actual mixed-version Steam
loopback/native verification is still required.

Focused source tests: PokerNextHand, PokerNextHandHud (48 actual
source-emitted layouts across eight viewports). Existing PokerAutoStart,
PokerEveryoneSeated, PokerPhase2, PokerRoomTables, PokerWire,
RoulettePokerCoexist, OverlappingRoomWallet, SlotHostPokerProgress,
PokerResultUi, PokerPresentation, PokerSeatedHudStub and
PokerStripResultCoexist are unchanged regression contracts.
No runtime asset delivery required; the HUD uses its existing art.
