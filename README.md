<div align="center">

# SIDE A

**A pocket music player for the M5Stack Cardputer-ADV**

[Install](docs/install.md) · [Download v1.6.0](https://github.com/nullspinach/Side-A/releases/tag/v1.6.0) · [Make a cover](docs/covers.md) · [Key map](docs/player.md) · [Build & test](docs/development.md)

<img src="previews/side-a.gif" width="960" alt="An illustrated Cardputer-ADV with Buddy dancing to Neon Run beside the Afterglow motion cover">

<sub>Neon Run · firmware renderer inside an illustrated enclosure · 240 × 135 display at 3×</sub>

</div>

I wanted a music player where the little guy on the screen could hang off the album art. Then I took the cover away and gave him the whole stage.

Side A plays files from a microSD card. The music drives the footwork, the spectrum, the RGB LED and, if you want, the cover itself. Everything runs on the ADV. You can leave your phone at home.

```console
root@nullspinach:~$ ls /sd/Music/
Neon Run.mp3    Neon Run.mjpg
```

[Download the Afterglow loop](https://raw.githubusercontent.com/nullspinach/Side-A/main/previews/Afterglow.mjpg) to use the animated sunset from the preview. Save it beside your track with the same filename and a `.mjpg` extension. [Cover instructions](docs/covers.md#afterglow-preview)

## First spin

1. **[Install Side A](docs/install.md)** on a Cardputer-ADV. Back up the device first. The full image replaces the running firmware and clears saved settings.
2. Copy [neon.mp3](firmware/main/neon.mp3) to `Music/` on a FAT32 microSD card. To try a moving cover, copy [testclip.mjpg](firmware/main/testclip.mjpg) beside it as `neon.mjpg`.
3. Insert the card with power off. Boot, press **Space**, then **E** and **Enter** to lock in Moonwalk. **Z** lets Nullspinach pick the next move.
4. Tap **P** to change how the cover reacts. Tap **L** to cycle the LED through Beat, Spectrum, Off and Steady.

The [release](https://github.com/nullspinach/Side-A/releases/tag/v1.6.0) includes a ready-to-copy demo folder with both files already named.

## On the tape

| File | What plays |
| --- | --- |
| `.mp3` | MPEG Layer III, mono or stereo, 8–48 kHz. Basic ID3v2.3 and v2.4 title, artist, album and JPEG art. |
| `.wav` | RIFF/WAVE, uncompressed signed 16-bit PCM, one or two channels, 8–48 kHz. |
| `.jpg` | Baseline JPEG still. The cover tool makes an 84 × 84 square. |
| `.mjpg` | A silent loop of 84 × 84 JPEG frames. [Convert a video or picture](docs/covers.md) before copying it. |

The ES8311 output is mono. Stereo sources are mixed down at the song’s sample rate. Use the built-in speaker or the 3.5 mm jack. Side A has no Bluetooth audio, streaming or account setup. AAC/M4A, FLAC, Ogg, Opus, floating-point WAV and DRM downloads are unsupported.

## Give him the floor

<p align="center">
<img src="previews/Boot.gif" width="47%" alt="Headphones dropping into place during the startup animation">
<img src="previews/Moonwalk.gif" width="47%" alt="Nullspinach moonwalking beside the cover">
</p>

The gallery has [400 performances](docs/Performances.txt). The first 100 are character animations. The other 300 pair 25 dance routines with 12 expressions each. Jump by 12 to keep the expression and change the dance. Try **101** for Moonwalk / Starstruck and **113** for Running Man / Starstruck.

<p align="center"><img src="previews/Color-browser.png" width="480" alt="The on-device palette browser"></p>

Press **C** for [100 palettes](docs/Colors.txt). Pick one with the arrows, or press **A** to sample a color from the artwork. **Enter** saves it. **Esc** backs out.

## At the keyboard

| Keys | Player |
| --- | --- |
| Space / Enter | Play or pause |
| ← → | Tap to change tracks. Hold to seek, release to jump. |
| ↑ ↓ | Volume |
| R / S / G | Library, search, favorites |
| F / Q | Favorite a track, queue one from a list |
| M / P / Y | Cover mode, cover effect, built-in test loop |
| D / V | Full-screen character, movement range |
| H / Esc | Menu, back |

The arrows are printed on **, / ; .** and work directly. [All controls and troubleshooting](docs/player.md) · [Four cover effects with sound](previews/Cover-effects.mp4) · [How the firmware works](docs/development.md)

## Under the hood

The [decoder](firmware/main/player.c) feeds an audio queue. A [16-band analyzer](firmware/main/sound.c) listens to a separate copy of the samples. The [LED scheduler](firmware/main/sync.inc) uses the audio output clock to time its flashes. When the SD card is busy, the [motion reader](firmware/main/motion.inc) can skip a picture to give audio priority.

Build with ESP-IDF 5.5. Run `python tests/run.py` with GCC to exercise the renderer and detector without a board. [Test results and limits](docs/development.md#what-was-tested)

[MIT](LICENSE) for the original project files. [Credits and third-party notices](docs/Credits.txt).

<sub>side a · nullspinach · 2026</sub>
