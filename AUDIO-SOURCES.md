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
