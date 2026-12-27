# Poker3D audio sources

The revised in-game table and movement mix uses recorded Foley. These edited
clips are all 24 kHz mono PCM WAV; the new peaks range from 13–31% full scale.

| Game cue | Source |
| --- | --- |
| Check | Kenney Casino Audio: cardPlace3.ogg |
| Bet | Kenney Casino Audio: chipLay2.ogg |
| Raise | Kenney Casino Audio: chipsCollide2.ogg |
| Call | Kenney Casino Audio: chipsStack3.ogg |
| Fold | Kenney Casino Audio: cardSlide2.ogg |
| Deal | Kenney Casino Audio: cardFan1.ogg |
| Win | Kenney Casino Audio: chipsHandle3.ogg |
| Footsteps / landing | Joseph Sardin, Steps (slipper on tiling), #0179 |
| Sit / stand | Joseph Sardin, Chair (moving on tile), #0666 |

- [Kenney Casino Audio](https://kenney.nl/assets/casino-audio), by Kenney
  Vleugels, CC0 1.0. The files and original license notice were retrieved from
  the [CC0 Sounds mirror](https://cc0-sounds.exi.software/collection/kenney_casinoaudio/).
- [Tile steps](https://bigsoundbank.com/steps-slipper-on-tiling-s0179.html) and
  [chair movement](https://bigsoundbank.com/chaise-s0666.html), by Joseph Sardin,
  BigSoundBank, CC0.
- The existing short turn chime is unchanged. The three original synthetic
  booth sounds are still staged and unwired; no music has been included.
- `Build-Poker-SFX.py` generates the earlier original synthetic set. Do not
  run it over the current Foley files. `Prepare-Poker-Foley.py` produces this
  revision given the exact sources above in a scratch folder.

### Roulette wheel Foley

Release, contact, and pocket cues remain the original procedural one-shots from
`tools/Make-RouletteFoley.py`. Its fast/slow roll files are retained solely as
fallbacks if a recorded loop is missing or unreadable. The in-play **recorded
fast/slow** loops use real glass marbles on wood as a rim proxy, **not** a casino
wheel field recording:

- Original: [Glass Marbles Rolling on Wood](https://freesound.org/people/Solar01/sounds/661650/),
  Solar01, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Edited source: [Labyrinth roll-wood](https://github.com/spite/codevember-2026/blob/main/13/README.md),
  Jaume Sanchez, MIT; full notice: `licenses/roulette-roll-labyrinth-MIT.txt`.
- The approved 24 kHz mono proxy came from mono decode/resampling, low-cut,
  deceleration and envelope trims. Runtime extracts the .735–1.242s and
  1.577–2.278s body spans from that approved WAV, DC-centers and overlaps
  96/105ms with a circular raised cosine. No additional level boost or periodic
  start/stop envelope. The existing speed and spatial mix follows the visible
  wheel independently at each table.

### Recorded chip impact contacts

Clarisse's BigSoundBank studio recordings [Poker Chips #2](https://bigsoundbank.com/poker-chips-2-s0943.html)
and [Poker Chips #4](https://bigsoundbank.com/poker-chips-4-s0945.html) are
[CC0](https://bigsoundbank.com/licenses.html). Chip material/surface is not
certified by the recordings. The approved mono 24 kHz audition used edited
slices, filtered/resampled with short fades. Runtime extracts the .032–.201s
and .451–.601s individual hits, tapering the second lead-in. Each chip-on-chip
pulse plays only one hit; felt contacts and semantic bet/raise cues are unchanged.
Original clip identities remain available if files are missing.

`tools/Prepare-Recorded-Table-Foley.py` checks the exact approved input SHA256s
before producing the four runtime WAVs. Do not bundle the raw source,
multi-hit audition or proxy audition; only these runtime edits and the notices.

### Hall and exterior ambience

The two ambience WAV files are original, non-musical air textures generated
by python tools/Make-SceneAmbience.py. They contain no voices or field
recordings. They are optional 24 kHz, 16-bit mono PCM loops. The game fades
between the actual casino scenes over 650 ms, independently of jukebox
streams, wheel effects, and other game cues.

Set the process environment variable POKER3D_AMBIENCE to off (default), quiet,
or standard before starting Poker3D. Windows example:
    $env:POKER3D_AMBIENCE = 'off'
    .\Poker3D.exe

POKER3D_MUTE_SFX=1 overrides the ambience setting. This does not add a live
settings menu or change jukebox playback or volume.
