# Local jukebox configuration (Windows solo)

Nothing is bundled, scanned, or started automatically. Without an explicit
local catalog the jukebox keeps showing “No tracks installed.”

Set the process environment variable POKER3D_LOCAL_JUKEBOX to the absolute
path of a UTF-8 text catalog on a local drive. Each non-comment row is a short
display title, a literal tab, and an absolute local path ending in .wav.
Lines starting with # are comments. The catalog is read once on startup,
on a dedicated worker. At most four entries are exposed.
Only existing 16-bit PCM WAV files with one or two channels at 8–48 kHz
and no more than 128 MiB are supported by the streaming backend.

In solo mode, look at the jukebox from nearby and press E. Choose an entry
to start it or choose Stop. Closing the menu returns control without stopping
playback; leaving the room or exiting the game stops playback. Files are not
copied into the project or sent over the network. This does not change or
use the game’s effects lane. The Volume row cycles through 25%, 50%, 75% and 100%. Mute and Unmute
preserve the chosen level and affect only the jukebox. These controls are
session-local and may take effect after the queued playback buffers drain.
Cross-platform playback is not included.

For a room-synchronized entry, use three tab-separated columns: stable ID, display title, local path. IDs are 1–24 lowercase ASCII letters, digits, hyphens, or underscores. Each player supplies their own local mapping for the same ID. The room sends only ID, revision and elapsed time; it never sends paths or audio. Guests without a matching entry stay silent. Late join seeks to the host-reported elapsed time; precision depends on transport and device timing. The two-column format remains solo-only.
