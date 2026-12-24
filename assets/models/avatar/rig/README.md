# Poker3D character and animation rig

Open \`stick-avatar.blend\` in Blender 5.2 and choose an action on Poker3D Skeleton in the Action Editor. The GLB is a skinned interchange file with the same 19-joint skeleton and all 13 actions; work in Blender first and export exchange copies when ready. \`rig.json\` contains durations, eye mounts and bind data. \`verification.json\` records Blender export and exact comparison against the previous authored clips, geometry and bind poses.

| Clip | Seconds | Notes |
|---|---:|---|
| idle | 3 | Loop |
| walk | 1 | Loop |
| run | 0.667 | Loop |
| sit | 3 | Seated loop; not sit-down transition |
| takeoff | 0.300 | Jump wind-up and extension |
| fall | 0.467 | Jump descent; matching jump seams |
| land | 0.233 | Compression and return |
| throw_stand | 0.600 | Right-hand one-shot; release pose at frame 6 (0.200 s) |
| throw_sit | 0.567 | Seated right-hand one-shot; release pose at frame 5 (0.167 s) |
| hit_stand | 0.467 | In-place upper-body recoil |
| hit_sit | 0.433 | Seated upper-body recoil; neither hips nor legs leave the chair |
| hold_stand | 1.600 | Seamless right-hand carry loop; standing and locomotion |
| hold_sit | 1.600 | Seamless right-hand carry loop; seated pelvis and feet unchanged |

Carry loops animate only the right arm and follow the active torso in the game. In the solo preview, selecting an item plays carry; a throw briefly takes precedence. Third-person held items follow the animated hand; first-person rendering retains the existing view placement.

Both throw clips and both hit reactions finish at the same base pose they start from. Root and lower-body transforms follow the anchored standing or seated base the entire clip. No movement, hit rules, timing of game events or root motion is built into the files. Body is one PlayerColor material, with four in-game swatches; eyes are separate, swappable assets with named sockets. Units in GLB: meters, Y up, facing +Z.

\`PreviewRigData.h\` contains sampled rigid-delta fallback animation for the version of Caldera used by this preview. It is not skin-deformed rendering. The same authored clips also exist as editable actions and as real skin animation in GLB.
