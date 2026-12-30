# Main cashier: all five physical registers (current 60eabe8)
Private source review only. No new assets, placement changes, wallet migration,
protocol change (current 0x3E), or native multiplayer claim.

Cause: the existing V006 counter already has five registers, but the #48
logical target array contained only windows 2/4 at -1.048 and +1.048 m.
GrandStations enumerated two copies for every kind; main likewise allocated
and rendered two cashier interaction debug wires.

Fix: preserve original logical IDs 0/1 at windows 2/4, append windows 1/3/5
(-2.096, 0, +2.096 m), all measured from the exact raw GLB front-number
plaques. Keep the original physical cage, locked staff return, actual #48
snake queue, rug and side clipboard. Each target's independent .46m aim
half-width and .52m guest half-width leave deliberate inter-window separation.
Cashier enumerates five while Prize/Jukebox still enumerate two.
Debug F2 wires match the actual rotated local ray OBBs (not world AABB).
Ground host pose admission checks actual standing interior floor and rejects
seated, airborne, false elevation, exterior and inactive poses.
The same current E/open menu and shared wallet exchange service handles all
five; no teller ID or amount changes are added to CashierWire.

Verification (actual current source headers, existing CPU sprite/model stubs):
- Five exact V006 plaque centres (current pinned GLB SHA
  a9d06803c1a9f6ae84817c116c937e9fabd78d4007919f7a7cd0f2bc41094793)
  and four exact #48 cage/queue module SHA pins verified against current
  source manifest. Source-only before/after projection, not a native render.
- 125 local and encoded/authenticated host window approaches; 500 rejects
  at a different teller; 1106 continuous current queue/apron route steps.
  109 rear, through rope, midpoint gaps, clipboard and forged pose denials.
- Actual 10 independent host/guest debit/credit rounds for all five; 137
  chips exact each; duplicate, committed and wrong-site requests rejected,
  other guest wallet unchanged.
- Full actual CashierMenu/InteractionMenu CPU test opens with physical aim
  and E ten times (five per peer); 20 exact Confirm exchanges and held-click
  replay protection; failed aim/reach, Esc and captured cursor verified.
- Current ReserveCashierFunctional: 70 approaches, 198 apron points,
  1198 paths, 34 invalid cases; both 100-chip Register lanes unchanged.
  PrizeStaticDisplayV001 56 gates pass; Cashier, CashierKeypad and
  OnlineCashier pass; actual Reserve entrypoint witness passes.
- Historical Rev03StationPlacement line104 upper-floor assertion fails
  equally on unchanged baseline and candidate. It is not a new cashier
  regression; latest actual Reserve functional test passes. Native SDK
  compilation, current actual game launch and live host/guest are developer
  gates, not claimed by these source checks.
