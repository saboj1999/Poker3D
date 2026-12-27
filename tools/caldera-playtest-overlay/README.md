# Caldera rendering overlay used in the Windows playtest candidate

Apply the three reviewed source patches against the same native zoom/projection SDK source as the project’s exterior-range build. Build Graphics, replacing only the Graphics archive and matching physics_debug vertex SPIR-V in the SDK prefix. Keep the runtime and the shader paired: the old dispatch issues only 24 vertices, and the sphere rings require the expanded draw.

Use the overlay SDK as POKER3D_CALDERA_SDK. This is a local playtest pin, not an upstream merge. The scene patch writes only the frame slot whose fence has completed to avoid painting a stale object index with a newly recycled scene slot. Regression checks: hidden F1 off/on/off in the room with the real roulette ball; hidden poker checks and Gunther; native two-frame SceneSSBO readback.
