# Blackjack presentation-only clarity follow-up (#384)

Private follow-up to the exact PR #43 cap correction
(abd149951948d93212b0979736cb7c4eacb867d3, release 6f288d5).
No payout, game state, wire, stake range, ownership or cap change.

- Keep legal gameplay actions in a short centered row, seat and camera
  utilities separately below. Use the existing proven plain keycaps
  and row placement; no new art. E leaves the seat; S stands the hand.
  J/K explicitly hold to look, offered only for available cards.
- Opt Blackjack status into stacked rows only. Other existing panels
  retain their rendering/measurements. A narrow window gets readable
  status instead of an extremely wide compressed single line.
- Show natural Blackjack and dealer natural distinctly, show visible
  dealer rank/suit and that the other card is hidden; mixed split
  wins/losses with total net zero no longer mislabel the round as a
  Push. Exact net and gross returned remain distinct. On solo
  re-seating after an away result, the visible resolved cards return
  with the displayed result; this does not restart or settle the round.
- Online fixed 10-chip entry remains the prior limitation; it is not
  expanded in this patch. Solo existing legal stake range unchanged.

Checks: eight viewports, 7 HUD states (56 actual emissions), no overlap
between action/utility/status/wallet, in-window, legal controls,
cleanup on leave, online spectator/next-hand peek eligibility, pure
label tests. Original 16 deterministic scenarios and card placement
data/settlement output unchanged byte-for-byte, 96 source viewport
states re-run, original host two-seat recipient privacy and split
settlement, 16 layout configurations every card >4 mm clear. Existing
PokerStripResultCoexist and PokerSeatedHudStub pass. Native Caldera
camera/gameplay and Steam still require review.

Dependency #42: its original closed top-center Rules box intersects
this new status at 640x480/720x960 in 11 measured states. If #42 and
this change are composed, move Blackjack's closed Rules to the empty
left flank of the action row, using the same concrete row scale as
Poker. The private tested composition recipe has zero intersections
across all 56 views; do not publish a combined branch. Rebase/review
after actual upstream merge, preserve modal input semantics.

V002 visual refinement: Blackjack-only increased text and word tracking,
larger compact-screen control scale, wider key/label/item gaps, extra
status and header padding, compact "Hold hand"/"Hold dealer" controls,
and a separate explicit hidden-hole-card line. Preserves every action
and amount, no art or rule change. Actual 96 emitted UI states include
cap-five, cap-one, cap-double, natural/dealer natural, mixed split, soft
hand and hit; glyph sprites have zero rectangle overlaps, Blackjack
same-row gap >=2.25px and glyph-cell height >=9.69px in these states.
Existing #42 composition is separately refreshed; never publish a
combined audit branch or modify either published draft.

V003: when no legal initial stake fits, the status headline also says the
wallet limit (or low balance/sync) rather than inviting an impossible bet.
This is presentation only; same legal controls and wallet authority.
