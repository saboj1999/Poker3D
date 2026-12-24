# Poker3D player avatar

Original one-color Sculta stick figure in a T-pose, no clothes or mouth. Each eye loads independently at a mount in `src/main.cpp`. The preview shows all four future player-slot colors: red, blue, yellow, and purple. It does not assign slots over the network or contain a skeleton.

Run Sculta strict scene export in this folder for `avatar.sculta` and `avatar-eye.sculta`. From the repo root, run `node tools/prepare-table-materials.mjs avatar <red|blue|yellow|purple>` once for each color and `node tools/prepare-table-materials.mjs avatar-eye`. The overlay uses diffuse PNGs because this SDK does not reliably render GLB color factors. All four versions share one source mesh.
