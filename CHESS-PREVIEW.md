# Grand Hall chess preview

One modular v005 chess station sits at world (5.5, 0, -5) between the poker and roulette areas. White faces the casino entrance side of the board; Black sits opposite. Seating starts when both players sit. A walk away during a match reserves your color and does not start a clock; return to the same side to make a move.

- E: Sit or stand.
- Click/left mouse: Select a piece and play a highlighted destination.
- B: Alternate between the chess board and free look.
- I: Inventory; board input waits until it closes.
- Q/R/B/N: Choose the promotion piece.
- R after a finished game: Vote for a rematch.

Amber: last move. Blue: selected piece. Green: legal move. Orange/red: check/checkmate. The active player or both participants (for results) receive a HUD notice independent of seat occupancy. Actual room disconnect ends a running match rather than letting a reused network slot inherit the color.

Launch the game from its runtime directory with the authorized chess assets. Solo preview uses the internal chess bot; private rooms require the same build on both Steam clients. In Relax, V toggles POV and hold right mouse to zoom; B toggles the overhead board view.

Repeatable verification: --chess-hidden-test runs the authored meshes, seat, projection, moves, leave/reseat and Scholar mate. tests/ChessRules.cpp covers perft, specials and draws. tests/ChessRoom.cpp covers authority/wire expectations. tests/ChessSteamLoopback.cpp covers the local host/guest packet routes. tests/ChessTableView.cpp covers picking from both seats and high DPI. A remote Steam invite and in-person appearance are separate playtest checks.

## Export for analysis
Press F8 after at least one move of your match. You can save the current
position or the completed result, including after you stand. On Windows,
the game writes numbered PGN exports to Documents/Poker3D/Chess without
overwriting files. The last game remains exportable until a rematch resets
the board or you leave the room. If a Steam guest sees "Chess moves still
syncing", wait a moment and press F8 again. The PGN does not include Steam IDs.
Open the PGN in a chess GUI or importer, then start its analysis engine.
An unfinished game ends with *, and a completed game records its result.
