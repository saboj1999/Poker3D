# Poker3D multiplayer Phase 1

This is a private development build (Steam test App ID 480). Open
\`out/win-multiplayer-phase1/Release/Play-Phase1.cmd\` on Windows. Steam must be
running and signed in. The same Phase 1 build is required on all PCs.

1. Host: choose **Host**, enter one to three invited friends' SteamID64s, and
   choose **Start**. Your host SteamID64 is shown in the room. Do not enter a
   Steam friend code or your own ID into the invite fields.
2. Guest: choose **Join** and enter the host's SteamID64. Each player spawns
   standing. Walk to a stool and press **E** to claim or release it. The host
   owns seat assignments; one stool cannot have two occupants.
3. **Esc** opens a local menu with **Resume / Leave to Title / Exit Game**.
   Other players keep moving while that menu is open. A guest departure frees
   their seat, and host loss returns guests to the title screen.

Menu navigation: mouse or Up/Down, Enter. Paste a SteamID64 into a field with
Ctrl+V or type digits directly. Settings is intentionally disabled. Solo local
Hold'em is still available with \`--holdem\` from the same build directory.
No online poker rules, betting, money transfers, or real stakes are part of
this phase.

Windows build, menu/ID validation, wire/seat contention, and the real Steam
local socket-pair test (one host, three local socket guests) passed. Four PCs
over Steam and the interactive visual menu were not exercised automatically.
This build is staged locally, not published or distributed.

Next: Phase 2 puts hand actions, seat locks, private cards, shared state and
host board controls on the host. Phase 3 packages and playtests on four PCs.
