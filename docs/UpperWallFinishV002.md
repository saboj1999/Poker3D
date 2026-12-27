# Upper wall finish v002 (visual-only)

The physical four-divider repair and doorway seam support remain exactly as composed. V002 only adjusts U on the appended upper walnut/ivory wall faces. Both wings remain the exact same triangle positions/indices/normals/V, same size and same floor support at all sampled tolerances. Brass caps/stone/carpet unchanged. No protocol, gameplay or collision changes.

Replace the *paired* previous combined wings (not older independent v032/seam overlays) with the exact two paths in White-House-Upper-Wall-Finish-v002-Runtime-REVIEW.zip. Extract its caldera directory and provide it as PhysicalPortalSeamOverlayRoot when running the existing installer with ReleaseV010. Existing all-file preflight checks run before copying; old combined or unknown asset bytes fail closed. No new executable marker needed; the physical repair marker is unchanged.

The manifests pin only these two new hashes. Historical composition input hashes and old composed receipt remain available. Rebuild support tool accepts either exact historical or exact finish pair, and original geometry bake remains the only movement authority.

Validation: tools/Check-UpperPortalSeamAssets.py verifies the exact review archive (both paths required). tests/UpperWallFinishV002.py compares exact prior actual archive subset to candidate, confirms every changed byte is only appended U, rejects unknown pairs, validates both manifest references and support bake. Native install/run and lighting checks remain required before shipment.
