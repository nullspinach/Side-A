# Playing music

Put the files at the root of a FAT32 microSD card or in **Music** or **Songs**. Side A descends up to four directory levels from the root under those two folders. It skips dotfiles and sorts by path. Up to 512 tracks fit, depending on available memory and filename length. Power off before changing the card and restart to rescan.

**S** searches title, artist, album and path as you type. The screen font is ASCII. Some tag characters appear as question marks. Untagged music uses the filename. A short filename is often the easiest fix for a hard-to-find song.

## Controls

The physical arrow keys are comma **←**, slash **→**, semicolon **↑** and period **↓**. Use them directly. Hold **Alt** to type their punctuation in search.

| On the player | Action |
| --- | --- |
| Space / Enter | Play, pause or resume |
| ← / → | Previous or next track. Hold for 420 ms to seek in steps of five seconds. Keep holding to speed up, then release to jump. |
| ↑ / ↓ | Raise or lower volume by three points |
| X | Stop and rewind |
| A / T | Toggle shuffle / cycle repeat off, one, all |
| R / S / G | Open the library / search / favorites |
| F | Add or remove the current favorite |
| H / Esc | Open the menu / go back. Move with arrows and confirm with Enter. |

| In a list | Action |
| --- | --- |
| ↑ / ↓ | Move one row |
| ← / → | Move one page of four. Short lists step by one row. |
| Enter | Play the highlighted track |
| Tab | Switch between typing a search and operating on its results |
| Q / F | Queue a single next track / toggle a favorite. Press Tab first if typing. |

| On stage | Action |
| --- | --- |
| E | Open the [dance gallery](Performances.txt) |
| ← / → or ↑ / ↓ in the gallery | Move by one or twelve entries |
| Enter / Space in the gallery | Lock this performance for the session |
| Z | Resume automatic choreography |
| V / D | Change movement range / toggle full-screen character |
| B | Replay the startup animation |
| C | Open the [color browser](Colors.txt). Arrows preview, A picks an artwork accent, Enter saves and Esc cancels. |
| L / K | Cycle Beat, Spectrum, Off, Steady / set LED brightness in four steps |
| M / P / Y | Select Auto, Still or Off / cycle [motion effects](covers.md) / try the built-in clip |

The player saves display choices, favorites and a playback position to internal flash. It waits for you to press play after boot and starts at 14% volume. Moving a file changes its path identifier and can break a saved favorite.

## Listening notes

- **Headphones** — The [ADV jack](https://docs.m5stack.com/en/core/Cardputer-Adv) switches the amplifier off in hardware. Insert the plug fully at low volume. The player cannot report whether a plug is present. Bluetooth earphones need an external transmitter.
- **Unexpected silence** — Check the source on another player, volume and pause state. Try the supplied demo. For WAV, use plain PCM format tag 1 at 16 bits. A file extension alone does not tell you the encoding.
- **Convert an unsupported file** — With FFmpeg installed, `ffmpeg -n -i "input.flac" -ac 2 -ar 44100 -c:a pcm_s16le "output.wav"` makes a compatible copy.
- **Slow seek** — The first seek into a new MP3 section may scan frame headers. Later jumps can reuse the index. Without a frame count, duration is an estimate. Seeking while paused preserves pause.
- **Stutter** — Compare the same passage with M set to Off, then Still. If only a motion cover causes trouble, reconvert it or test another card. If the speaker buzzes, lower the volume and compare the jack.
- **No art** — See [lookup order and formats](covers.md). Try Y to separate a decoder problem from an SD filename problem.
