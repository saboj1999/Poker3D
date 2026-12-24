# Poker3D audio pass

## Wired in the Windows preview

| Cue | Trigger | Sound |
|---|---|---|
| Your turn | Local player becomes the acting seat, once | Existing two-note turn chime |
| Check | Accepted check | Quick knock |
| Bet | First wager on a street | Light chip clack |
| Raise | Accepted increase to an existing wager | Stronger chip sound |
| Call | Accepted match of the current wager | Short chip push |
| Fold | Accepted fold | Card slide |
| Deal | New hand or new community cards | Short card deal |
| Win | Local player receives more than they committed | Small payout cue |
| Tile footsteps | Actual local grounded travel at walk/run stride distance | Two alternating takes |
| Seat / stand | Confirmed local seat transition | Separate stool cues |
| Land | Falling-to-land transition | Soft impact |

Rejected actions don't make success sounds. Betting audio originates from
accepted game actions, not keypresses. Online snapshots carry the host's latest
accepted action and its revision (cosmetic only, no hand information). A
newly connected guest does not replay the prior action. Multiple accepted
actions received in the same render tick can collapse to the latest cue.
Use the same protocol-6 build on every PC. The Windows sound playback keeps
separate table and movement slots; it doesn't crowd out the existing turn
chime. Set POKER3D_MUTE_SFX=1 to mute all cues for a process; the older
POKER3D_MUTE_TURN_CUE=1 still mutes just the turn cue.

## Ready assets, not wired yet

- Booth open, confirm, denied: play when CAL-123 exposes the relevant menu
  lifecycle and Poker3D has the corresponding authoritative outcome. Never
  play a confirmation just for hitting a button.
- Ship the invented foley from assets/audio; source and CC0 details are in
  AUDIO-SOURCES.md. No recordings from an external sound pack were needed.

## Next sound assets to design

- Table: shuffle; separate card flip, muck and board reveal; blind posting,
  all-in accent, chip landing rattle, split-pot payout and next-hand cue.
- Movement: jump takeoff, more tile step variations, remote spatial steps and
  stool sounds, different footsteps if a second floor material is introduced.
- Menus and booths: focus, adjust amount, accept, cancel, unavailable,
  registration drawer, chip tray, ticket dispense/feed, prize pickup, jukebox
  selector and mechanism.
- Atmosphere: subtle room tone and optional separately licensed jukebox
  tracks with an independent music volume; no real casino chatter required.
- Gag items: per-item pickup/use/impact, first a squeaky duck. Add distance
  attenuation and per-category settings before layering many tracks.

The current pass is Windows-only, non-spatial SFX. Keep actual audition,
remote-machine play, and a portable/mixed audio backend separate from the
source and transport smoke checks. No booth gameplay, licensed music, or
wallet changes are part of this pass.

Remix: wired table and movement cues now use quiet CC0 recordings from Kenney and Joseph Sardin. The staging location is out/win-audio-foley/Release; network protocol 6 is unchanged.

Audio performance follow-up: main-thread cue submission uses a bounded lock-free queue; WAV preload, WinMM devices, and the same turn chime run on one audio worker. Windows user preview: out/win-audio-smooth/Release/Poker3D.exe. Protocol and Foley files unchanged. Queue stress and hidden room smoke passed; audible frame pacing still needs a live listen/playtest.
