# Poker3D multiplayer Phase 2

Launch out/win-multiplayer-phase2/Release/Play-Phase2.cmd. This is the local
Windows developer preview using Steam App ID 480. Everyone must use the same
Phase 2 build; the Phase 1 wire version is incompatible.

- Start from Host / Join, using SteamID64s and the private allowlist. Everyone
  starts standing; use E by a free stool to sit.
- When at least two seated players have chips, the host looks at the Dealer
  Board and presses E to start or advance, or uses N as a shortcut.
- Use C to check/call, F to fold, R to bet/raise, Up/Down to adjust, and A to
  go all-in when legal. Hold H to peek at your hand and K for community cards.
- You cannot stand up or change seats in an active hand. Trying shows a HUD
  warning. The host resolves turns, blinds, the deck, payouts and disconnect
  folds. Other players do not receive your unrevealed cards.
- Table chips are session-only pretend chips; the cash display is cosmetic.
  No cashier, cash exchange, real stakes, persistent economy or host migration.
  Losing the host returns everyone to title.

Windows build passed. Host CPU tests cover stale/out-of-turn actions, selective
reveals, disconnects, rotation, and payouts. Local Steam socket pairs delivered
two complete hands to three guests with matching state and payouts. The final
build removes placeholder cards and chips without changing that tested network
path. No four-PC Steam session or interactive visual demo was run for Phase 2.
Packaging and a four-PC playtest are Phase 3.
