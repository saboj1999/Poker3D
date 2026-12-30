# Rev16 room admission and message assignments

Rev16 changes ordinary room magic to P3D 0x40 and experimental mixed room magic to NPFH. Older peers must fail before authenticated admission, even if optional slot/arcade geometry bits match. The feature bits remain independent of the room family: slots 1, arcade 2, slot bonus 4. Optional lounge stays disabled pending exact art and a separate future matching gate.

| Request / state IDs | Authority |
| --- | --- |
| 32 / 33 | Existing slot room game |
| 44 / 45 | Recovery quiz, authenticated recipient only |
| 46 / 47 | Impossible quiz, authenticated recipient only |
| 48 / 49 | Slot feature bonus, distinct from legacy slot state |
| 50 / 51 | Shared pint/bar interaction |

Never place private editorial data or answer banks in the executable or the distributed guest ZIP. Runtime host provisioning uses explicitly configured local paths; no client request controls the bank path. A host-issued session token or nonce is bound to the authenticated connection and independently validated before a state mutation. A recipient-only packet is not broadcast. Missing or invalid host data disables its private feature, never uses a synthetic fallback in production. Test fixtures use synthetic material only.

This allocation reserves IDs only; implementation and actual native loopback verification are required before advertising any new feature as live.
