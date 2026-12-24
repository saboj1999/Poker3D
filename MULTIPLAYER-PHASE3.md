# Poker3D Phase 3 — private four-PC playtest

Windows ZIP: out/dist/Poker3D-Phase3-PrivatePlaytest.zip
SHA-256: 3F2F301E4A5CEFC88129DDA66EF337DCBD5A373DF3AF39E192D28E48F7EC5E10

Everyone extracts the same ZIP and opens Poker3D.exe. START_HERE.txt has setup,
controls, and a short four-PC checklist. Host/Join still use the private
SteamID64 allowlist; Steam overlay invitations and room codes are not included.

The room now waits for a matching Poker3D protocol handshake before assigning
a slot or sending game state. It rejects protocol 3 clients/hosts; use the
same package on every PC. Full and duplicate connections have separate
messages; disconnect/fold and return-to-title behavior is unchanged.

Verified: protocol regression, Windows build, 30 draws from staged package,
127 manifest items from fresh ZIP extract, and two completed poker hands with
three local guests via Steam socket pairs (no installed SDK on PATH).
Separate-PC connectivity and a four-person play session remain unverified.

Repackage a new matching Steam-enabled build with
.\tools\New-PlaytestZip.ps1 -TitleMenu -ReleaseDir <build-output>
-VisualStudioRoot <VS-installation> -VcpkgShare <vcpkg-triplet-share>
(written on multiple lines here; invoke as one PowerShell command).
This development build uses App ID 480, not a public release.
