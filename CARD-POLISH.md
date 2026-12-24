# Card-polish playtest
Private Windows build: out/dist/Poker3D-Phase3-CardPolish.zip. It keeps the Phase 3
network protocol unchanged; use the new ZIP on all PCs to see the same visuals
and hear the turn cue. The existing base ZIP is kept as a fallback.
- H peeks at your cards and K at the board. The target is framed for the
  framebuffer aspect ratio and kept beyond the SDK near plane.
- F4 shows mesh shading normals or mapped felt normals. The switch starts off.
  The build uses the matching local normal-debug/sprite SDK from the
  Caldera-agent/tasks/poker-polish-1949/sdk folder; older SDKs use the prior
  room shader behavior without the toggle. No engine release branch was edited.
- Cards use an alpha-channel specular mask. After regenerating their art, run
  tools/Set-MatteCards.ps1. The atlas's blind/dealer markers stay unmodified.
- Windows plays a brief two-note cue only on entering a local turn. Set
  POKER3D_MUTE_TURN_CUE=1 to mute it for that process.
