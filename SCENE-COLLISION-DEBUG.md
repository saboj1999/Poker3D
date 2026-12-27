# Scene collision overlay

While playing on the casino map, press **F5** to toggle the local scene
collision overlay. **F1** still shows physics bodies, **F2** shows interaction
triggers, and **F4** still shows normals. F5 adds no network messages and
doesn't change collision or movement.

- **Cyan:** boundaries of lower-floor walk support and exterior terrain.
- **Violet:** baked stair treads and raised-floor support boundaries.
- **Pink:** authored balcony/stair guard volumes, upper wall clearance, and
  selected large walk-controller footprints (bars, card tables and reserve props).

These guides show the runtime collision and support representation, not render
mesh wireframes. Near a stair or balcony edge, check the violet support and
pink barriers together. The cyan lower-floor mask and violet treads are
separate layers; the controller evaluates both on approaches. The overlay is
depth-tested and follows the current scene through doors. Its geometry is
uploaded once per scene on demand and reused for subsequent toggles.

Windows runtime acceptance: `Poker3D.exe --scene-collision-smoke-test`. This
exercises a held toggle, entry and exit in one window, and disable/re-enable
without changing F1/F2. It does not diagnose a specific collision defect.
