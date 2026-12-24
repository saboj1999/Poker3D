# Poker3D wallet HUD preview

From the project root, use the staged build:

    Push-Location out/win-wallet-hud/Release
    try { .\Poker3D.exe --holdem } finally { Pop-Location }

The top-left HUD distinguishes session-only fake cash from the live local
Hold'em chip stack. Cash starts at 5000 per local seat and doesn't change when
betting; there is no buy-in, purchase, persistence, or shared network balance.
Movement-only Steam mode has no authoritative table stack and displays --.
The existing turn, pot, and action labels are retained.

For a fresh Windows build, use the README's SDK instructions with
POKER3D_CALDERA_SDK pointing to the absolute path of out/sdk-cal121-preview.
Use a new build directory and the existing Windows x64 dependency prefix.
This is a local preview SDK with CAL-119 and CAL-121; the separate CAL-117
normal-map review and F4 debug preview are not included. No SDK binaries are tracked.

The original vector-drawn cash and chip icons were created with Spot (OpenAI).
Regenerate their transparent PNGs using tools/New-WalletHudIcons.ps1.

Larger-text preview: run out/win-wallet-hud-large/Release/Poker3D.exe --holdem from its own directory. For a fresh build with adjustable HUD size, point the SDK setting at the absolute path to out/sdk-cal121-large-hud-preview.
