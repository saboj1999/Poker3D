# Roulette full bet stacks

Every accepted chip occupies one layer in the player's stack on that betting
square. Layers preserve the original denomination and order. Undo removes
only the latest accepted chip; clearing the round releases the render objects.
The existing limit of 128 accepted wager actions per player per round is
unchanged, along with all balances, rules, and poker chip presentation.

Multiplayer protocol 0x1F replaces the 12-layer roulette snapshot field with
variable-length, 3-bit denomination stacks. The packet is bounded by the
existing extended roulette message limit. Earlier 0x1E builds must not be
mixed with this build.

Verification: tests/RouletteFullStack.cpp, --roulette-stack-smoke-test, and
--steam-check on a Steam-enabled Windows build.
