<div align="center">

# Side A for M5Stack Cardputer-ADV

**An offline MP3 and WAV player for the M5Stack Cardputer-ADV (K132-Adv).**

[Downloads](#downloads) · [Install](#install-side-a) · [Add songs](#add-songs) · [Photo covers](#use-a-picture) · [Video covers](#use-a-video) · [All keys](#all-keyboard-shortcuts) · [Troubleshooting](#troubleshooting)

<img src="previews/side-a.gif" width="960" alt="Side A playing Neon Run on an illustrated Cardputer-ADV. Buddy dances beside the animated Afterglow sunset.">

<sub>Neon Run · Afterglow motion cover · Lime palette · firmware rendering inside an illustrated enclosure</sub>

</div>

Put a song on a microSD card and press **Space**. Buddy dances to the music, the spectrum moves and the RGB LED follows the beat. Listen through the built-in speaker or the 3.5 mm jack. No phone, account or internet connection is needed.

**Cover art is optional.** If Side A finds no usable artwork, your song still plays. Buddy gets a larger stage, with no placeholder cover. If your MP3 already contains a picture or the folder has shared art, you may still see a cover. Press **M** until you see **COVER / OFF** to hide it.

| With a JPG cover | Without artwork |
| :---: | :---: |
| ![Buddy dancing beside a still cover](previews/cover.png) | ![Buddy fills the open space beside the spectrum](previews/no-cover.png) |

## Downloads

| Get this file | What to do with it |
| --- | --- |
| [Cardputer-ADV firmware · v1.6.0](https://github.com/nullspinach/Side-A/releases/download/v1.6.0/Side-A-v1.6.0-ADV.bin) | Flash this full image from your computer. **Back up first.** |
| [Demo song and moving cover](https://github.com/nullspinach/Side-A/releases/download/v1.6.0/Side-A-demo.zip) | Extract the ZIP and copy its `Music` folder to your microSD card. |
| [ADV Cover Maker](https://github.com/nullspinach/Side-A/releases/download/v1.6.0/Side-A-cover-tools.zip) | Extract this on your computer to turn a photo or video into a cover. |
| [Neon Run still image](https://raw.githubusercontent.com/nullspinach/Side-A/main/previews/Neon-Run.jpg) · [Afterglow video loop](https://raw.githubusercontent.com/nullspinach/Side-A/main/previews/Afterglow.mjpg) | Save either file and rename it to match your song. Both are ready to use. |
| [Checksums](https://github.com/nullspinach/Side-A/releases/download/v1.6.0/SHA256SUMS) · [Release notes and source](https://github.com/nullspinach/Side-A/releases/tag/v1.6.0) | Verify the release files or build the firmware yourself. |

**Already running Side A?** Skip to [Add songs](#add-songs). You can change music and covers without flashing again.

**Just want to try it?** Once Side A is installed, extract the demo ZIP and copy its `Music` folder to a FAT32 card. With the ADV off, insert the card. Power on, press **S**, type `neon` and press **Enter**.

## Install Side A

Use an **M5Stack Cardputer-ADV**, a USB-C **data** cable and a FAT32 microSD card. Check the [model and G0 button location](https://docs.m5stack.com/en/core/Cardputer-Adv). The original Cardputer and Cardputer v1.1 have different hardware. This build targets the **ADV only**.

> [!WARNING]
> Flashing the full image replaces the bootloader, partition table, boot selection and application. It clears saved settings. Make a private backup first, even if you use a second app slot. Stop if your board uses secure boot or flash encryption.

### 1. Check the download

Download the firmware BIN and checksums above. Open a terminal in the download folder. Compare the printed hash with the `Side-A-v1.6.0-ADV.bin` line in `SHA256SUMS`. If they differ, stop and download the file again.

- **Windows PowerShell** — `Get-FileHash .\Side-A-v1.6.0-ADV.bin -Algorithm SHA256`
- **macOS** — `shasum -a 256 Side-A-v1.6.0-ADV.bin`
- **Linux** — `sha256sum Side-A-v1.6.0-ADV.bin`

### 2. Connect the Cardputer-ADV

1. Power off, remove the microSD and disconnect USB. Leave the side switch **OFF**.
2. Hold **G0** while plugging in USB-C. Release G0 when the ADV powers up.
3. Close any serial monitor. Find the new port under **Device Manager → Ports** on Windows, `/dev/cu.usbmodem*` on macOS or `/dev/ttyACM*` on Linux.
4. Install [Python 3](https://www.python.org/downloads/) if needed. Run the following commands in a Python environment. Replace **`COM7`** in every command with your port. Use `python3` if that is your Python command.

```sh
python -m pip install "esptool>=4.8,<5"
python -m esptool --chip esp32s3 --port COM7 flash_id
```

Confirm **ESP32-S3** and **8 MB** of flash. Stop if the hardware differs. If the port disappears after a reset, repeat the G0 step and check the port again.

### 3. Back up, then flash

Choose a new backup filename if `before-side-a.bin` already exists.

```sh
python -m esptool --chip esp32s3 --port COM7 read_flash 0x0 0x800000 before-side-a.bin
```

Check that the backup is **8,388,608 bytes**. Keep it private because it may contain credentials. When you're ready to replace the firmware, run the write command and wait for hash verification.

```sh
python -m esptool --chip esp32s3 --port COM7 write_flash 0x0 Side-A-v1.6.0-ADV.bin
```

The full image goes at **`0x0`**. No separate erase step is needed. Disconnect USB and power off before inserting the card.

<details>
<summary><b>Restore the previous firmware</b></summary>

This replaces everything currently in flash. Use only your own verified 8 MB backup from the same device. Enter download mode again with G0, check the port and run the command with your backup filename.

```sh
python -m esptool --chip esp32s3 --port COM7 write_flash 0x0 before-side-a.bin
```

For factory recovery, see [M5Stack’s Cardputer-ADV downloads](https://docs.m5stack.com/en/core/Cardputer-Adv).

</details>

## Add songs

**First listen** — Extract [Side-A-demo.zip](https://github.com/nullspinach/Side-A/releases/download/v1.6.0/Side-A-demo.zip). Copy `Music/Neon Run.mp3` and `Music/Neon Run.mjpg` to the card, keeping them together. The demo includes the **flower animation**. The sunset in the banner is a [separate cover](#match-the-preview).

**Your own music** — Put MP3 or WAV files at the top of the card or inside `Music` or `Songs`. You can organize albums inside either folder.

```text
microSD/
├── Music/
│   ├── Night Bus.mp3
│   ├── Night Bus.jpg
│   ├── Neon Run.mp3
│   ├── Neon Run.mjpg
│   └── Coast/
│       ├── 01 Arrival.wav
│       ├── 02 Platform.wav
│       └── cover.jpg
└── Songs/
    └── Late Shift.mp3
```

1. Safely eject the card from your computer. Insert it into the powered-off ADV and turn it on normally, without holding G0.
2. Press **R** to browse or **S** to search. For the demo, type `neon` and press **Enter**. Volume starts at **14%** on every boot.
3. Use **↑** and **↓** for volume. Press **Space** to pause or resume. Power off before changing the card and restart to rescan.

Side A sorts by path and scans up to four folder levels from the card root under `Music` and `Songs`. It ignores names starting with a dot. The library holds up to **512 tracks**, depending on available memory and filename length. Moving or renaming a song can break its saved favorite or resume point.

### Supported audio

| Format | Requirements |
| --- | --- |
| `.mp3` | MPEG Layer III, mono or stereo, 8–48 kHz. Reads basic ID3v2.3/v2.4 title, artist, album and embedded JPEG art. |
| `.wav` | RIFF/WAVE, uncompressed signed **16-bit PCM** (format tag 1), mono or stereo, 8–48 kHz. |

The Cardputer-ADV’s ES8311 output is mono. Side A mixes stereo channels at the song’s sample rate. A fully inserted 3.5 mm plug switches the speaker amplifier off in hardware. Bluetooth audio and streaming are unavailable. Wireless earphones need an external transmitter.

AAC/M4A, FLAC, Ogg, Opus, 24-bit or floating-point WAV and DRM downloads are unsupported. For an unprotected file, [FFmpeg](https://ffmpeg.org/download.html) can make a compatible copy.

```sh
ffmpeg -n -i "input.flac" -ac 2 -ar 44100 -c:a pcm_s16le "output.wav"
```

## Add cover art

**Same folder, same name, different extension.** The filename on the card matters, even if the title shown on screen is different. Keep the song’s original extension. For `Night Bus.mp3` or `Night Bus.wav`, use `Night Bus.jpg` for a photo or `Night Bus.mjpg` for a video.

### Use a picture

**Already have a baseline JPEG?** Copy it beside the song, name it `Night Bus.jpg` and select **Auto** or **Still** with **M**. Square images look best. Side A accepts baseline JPEGs up to 4096 pixels per side. For a ready-made example, [save this JPG](https://raw.githubusercontent.com/nullspinach/Side-A/main/previews/Neon-Run.jpg) and rename it to match your track.

**Starting with a PNG, WebP, BMP or progressive JPEG?** Convert it with [ADV Cover Maker](#make-a-cover-on-your-computer). The tool creates an **84 × 84 baseline JPG**. Simply changing `.png` to `.jpg` won’t convert the image.

**One picture for a whole album?** Put a single `cover.jpg` or `folder.jpg` inside the album folder. You can override it for one track with a matching JPG. Embedded MP3 art can also take priority over a shared JPG.

### Use a video

Convert your video to **`.mjpg`** with the tool below. Put `Night Bus.mjpg` beside `Night Bus.mp3`. Start playback and press **M** until **COVER / AUTO** appears. The clip loops silently while the song supplies the audio.

- **P** cycles **Plain** (normal speed), **Zoom + Rim** (pulse and border), **Rim** (border only) and **Tempo** (variable frame speed). The music stays at its normal speed.
- **Y** temporarily shows the built-in flower loop on the current song. Press **Y** again to restore your own artwork.
- A shared `cover.mjpg` works for a whole folder. A direct MP4, GIF or renamed video won’t play as a cover.

Motion covers use raw 84 × 84 baseline JPEG frames at a nominal 10 fps, with a 12,288-byte limit per frame. Tempo varies frame spacing from 55 to 165 ms. The loop runs independently of the song position and pauses during pause, seeking and other screens. Side A can defer a frame when audio needs the card.

### Make a cover on your computer

1. **Set up once.** Extract [Side-A-cover-tools.zip](https://github.com/nullspinach/Side-A/releases/download/v1.6.0/Side-A-cover-tools.zip). Install [Python 3](https://www.python.org/downloads/) with Tk and [FFmpeg](https://ffmpeg.org/download.html). On Windows you can put `ffmpeg.exe` beside `ADV Cover Maker.cmd` or add FFmpeg to PATH.
2. **Pick your artwork.** On Windows, double-click **ADV Cover Maker.cmd**. Click the first **Browse** button to choose a picture or video. You can also drag the artwork and song together onto the launcher.
3. **Pick your song.** Click the second **Browse** button and select the MP3 or WAV. This sets the output name and folder automatically. Without a song, the output follows the artwork’s name and location.
4. **Frame it.** The default crop fills the square. Check **Fit whole frame** to keep the edges and add padding. Click **Refresh preview** to check the result.
5. **For video only**, set **Start (s)** and **Length (s)**. Start `20` and length `6` make a six-second loop from 0:20. Start `0` and length `0` convert the full video, including a 1:20 clip of about 800 frames.
6. **Click Make cover.** Find the output path displayed by the tool. Move any existing cover first. If the input photo already has the intended output path, the tool saves the new copy in `ADV Covers`. Move the converted file beside the song on the card.
7. **Eject, insert and restart.** Choose **Auto** for video or **Still** for photos with **M**.

<details>
<summary><b>Command line on Windows, macOS or Linux</b></summary>

With Python 3.9+ and FFmpeg on PATH, open a terminal in the extracted tools folder. Use the actual paths to your artwork and song. Pick one command for a photo or video, or run both to make a pair.

```sh
python -x "ADV Cover Maker.cmd" --quick "photo.png" "Night Bus.mp3"
python -x "ADV Cover Maker.cmd" --quick "clip.mp4" "Night Bus.mp3"
```

The `-x` option skips the Windows launcher line. For a short video excerpt in PowerShell, run the command below. This video-only helper defaults to eight seconds and accepts 1–60 seconds. Use ADV Cover Maker for longer clips and frame validation.

```powershell
.\Make-Cover.ps1 -Video "clip.mp4" -Song "Night Bus.mp3" -Start 20 -Seconds 6
```

</details>

### Which cover wins?

In **Auto**, Side A tries these in order and uses the first one it can read.

| Priority | Example for `Night Bus.mp3` |
| --- | --- |
| 1 | `Night Bus.mjpg` beside the song |
| 2 | `Night Bus.jpg` beside the song |
| 3 | `cover.mjpg` in the same folder |
| 4 | Embedded JPEG in the MP3’s ID3v2.3 or v2.4 picture tag |
| 5 | `cover.jpg` in the same folder |
| 6 | `folder.jpg` in the same folder |

**Still** skips both video entries. **Off** hides everything, including embedded art. **No match** gives Buddy the wider layout shown at the top. If you keep both `Night Bus.mjpg` and `Night Bus.jpg`, you can switch between them with **M**.

### Match the preview

1. Copy the demo’s `Neon Run.mp3` into `Music`. Move the existing flower clip out of that folder if you want to keep it.
2. [Download Afterglow.mjpg](https://raw.githubusercontent.com/nullspinach/Side-A/main/previews/Afterglow.mjpg) and save it as `Music/Neon Run.mjpg`.
3. Restart, play **Neon Run**, press **M** until **Auto**, then **P** until **Zoom + Rim**. Press **C**, choose **001 Lime** and press **Enter**.
4. For the city skyline still, save [Neon-Run.jpg](https://raw.githubusercontent.com/nullspinach/Side-A/main/previews/Neon-Run.jpg) as `Music/Neon Run.jpg` and select **Still**. Press **M** again for **Off** to give Buddy the whole stage.

## All keyboard shortcuts

[Playback](#player-and-full-screen) · [Search and lists](#library-search-and-favorites) · [Covers and LED](#covers-buddy-and-the-led) · [Dances and colors](#dance-gallery-and-color-grid)

The **Cardputer-ADV** uses four punctuation keys as arrows. **Press them directly without Fn.** Letter shortcuts below are shown in uppercase for readability. Press the letter alone, without Shift. The top-left key is **Esc**.

| ← Left | → Right | ↑ Up | ↓ Down |
| :---: | :---: | :---: | :---: |
| `,` comma | `/` slash | `;` semicolon | `.` period |

### Player and full screen

| Key | Action |
| --- | --- |
| **Space** or **Enter** | Play, pause or resume. |
| **←** / **→** tap | Previous / next track. |
| **←** / **→** hold | Rewind / fast-forward. Hold for about 0.42 seconds, watch the target time, then release to jump. Starts in five-second steps and speeds up. A paused track stays paused. |
| **↑** / **↓** | Raise / lower the volume by three percentage points. |
| **X** | Stop and return to the beginning of the song. |
| **A** | Toggle shuffle. |
| **T** | Cycle repeat off → repeat song → repeat all. |
| **F** | Add or remove the current favorite. |
| **R** / **S** / **G** | Open the library / search / favorites. |
| **H** | Open or close the menu. Use any arrow to highlight an item and **Enter** to open it. |
| **Esc** | Return to the player. In the color browser, cancel the preview. |

### Library, search and favorites

| Key | Action |
| --- | --- |
| **S**, then type | Match the title, artist, album or file path. **Enter** plays the highlighted result. |
| **Backspace** / **Fn + X** | Delete one character / clear the entire search. |
| **Alt** + `,` `/` `;` `.` | Type that punctuation into the search instead of moving the selection. |
| **↑** / **↓** | Move one row, including while typing a search. |
| **←** / **→** | Move one page of four. Lists with four or fewer tracks move one row. |
| **Tab** | Switch between typing and the results list. From the library, enter search. |
| **Enter** or **Space** | Play the highlighted song in a list. While typing, **Space** inserts a space. |
| **Q** | Queue the highlighted song to play next. A second choice replaces the first. Repeat Song keeps looping until you change repeat mode or skip forward. |
| **F** | Add or remove the highlighted favorite. |
| **R** / **S** / **G** | From a list, switch to the library / a new search / favorites. |
| **Esc** | Close the list or search and return to the player. |

**To queue a search result**, press **S**, type part of the song name, move to it with the arrows, then press **Tab → Q**. Without Tab, letters like Q and F go into the search box.

### Covers, Buddy and the LED

| Key | Action |
| --- | --- |
| **M** | Cover mode. Auto → Still → Off. |
| **P** | Video effect. Plain → Zoom + Rim → Rim → Tempo. [Compare the four effects](previews/Cover-effects.mp4). |
| **Y** | Toggle the built-in test animation for the selected track. Press again to restore the track’s art. |
| **V** | Switch between **Dance** and **Free Roam** movement. |
| **D** | Toggle full-screen Buddy. |
| **B** | Replay the startup animation. |
| **E** | Open the dance gallery. |
| **Z** | Release a locked move and return to automatic dancing. |
| **C** | Open the color grid. |
| **L** | Cycle LED Beat → Spectrum → **Off** → Steady. To turn the LED off, stop at **LED OFF**. |
| **K** | Cycle LED brightness through 25%, 50%, 75% and 100%. |

<p align="center">
<img src="previews/Boot.gif" width="47%" alt="Buddy putting on headphones at startup">
<img src="previews/Moonwalk.gif" width="47%" alt="Buddy moonwalking beside artwork">
</p>

### Dance gallery and color grid

| Screen | Key | Action |
| --- | --- | --- |
| Gallery | **←** / **→** | Previous / next performance. |
| Gallery | **↑** / **↓** | Jump back / forward 12 entries. In the dance sets, this keeps the expression and changes the routine. |
| Gallery | **Enter** or **Space** | Lock the selected performance for this session. |
| Gallery | **Z** | Return to automatic selection and leave the gallery. |
| Gallery | **E** or **Esc** | Leave without choosing a new move. |
| Colors | **←** / **→** or **C** | Preview the previous / next palette. **C** steps forward. |
| Colors | **↑** / **↓** | Jump back / forward ten palettes. |
| Colors | **A** | Preview an accent sampled from the artwork. |
| Colors | **Enter** / **Esc** | Save the choice / cancel and return. |

**Try Moonwalk.** With automatic dancing on, press **E → Enter** to lock **101 Moonwalk / Starstruck**. **Z** returns to automatic dancing. The [400 performances](docs/Performances.txt) include 100 character animations and 25 routines with 12 expressions each.

<p align="center"><img src="previews/Color-browser.png" width="480" alt="The Cardputer-ADV color browser with a live palette preview"></p>

Browse [all 100 palettes](docs/Colors.txt). Side A saves the palette, cover mode, video effect, movement range, LED settings, shuffle, repeat, favorites and a playback position. It waits for you to press play after startup. Volume resets to 14%.

## Troubleshooting

| What you see or hear | What to check |
| --- | --- |
| **INSERT SD AND RESTART** | Power off, reseat the FAT32 card and restart. |
| **NO TRACKS** | Try one supported MP3 directly inside `Music`. Extract any ZIP first. Folders outside `Music` or `Songs` are skipped. |
| No cover, or the wrong cover | Check **M**, press **Y** again if the test clip is active, and check the [priority list](#which-cover-wins). Show file extensions on your computer to catch `Night Bus.mp3.jpg` or `Night Bus.jpg.jpg`. |
| Video looks frozen | Start playback, leave menus or full screen with **Esc**, and set **M** to Auto. Check the file ends in `.mjpg`. Press **Y** to test the built-in loop. |
| Cover Maker won’t open | Run `python -m tkinter` to check Tk. Run `ffmpeg -version` to check PATH, or put `ffmpeg.exe` next to the launcher. Extract the ZIP before launching. |
| Playback skips | Compare the same passage with **M** set to Off, then Still. If only video causes trouble, reconvert the clip or try a faster card. |
| First seek takes a while | The player may need to scan MP3 frame headers. Later jumps can reuse the index. Some MP3 durations are estimates. |
| Headphones are quiet or the speaker buzzes | Start low, seat the plug fully and check the volume. Compare with the demo track. |
| A title contains question marks | The display font is ASCII. Use a short, searchable filename if the tags contain unsupported characters. |
| Flashing won’t connect | Close serial monitors, check the USB data cable and repeat the G0 step. Recheck the port after each reconnect. |

## Build and test

The player uses a [decoder queue](firmware/main/player.c), a [16-band analyzer](firmware/main/sound.c) and an [LED scheduler](firmware/main/sync.inc) timed against audio output. Beat detection estimates musical attacks, so the response varies by song.

From a clone of this repository, open an activated **ESP-IDF 5.5** shell and run the following commands.

```sh
cd firmware
idf.py set-target esp32s3
idf.py build
```

To run the host checks from the repository root, use `python tests/run.py` with GCC on PATH. [Build details and test limits](docs/development.md) · [Cover generator source](tools/afterglow.c) · [MIT license](LICENSE) · [Credits and third-party notices](docs/Credits.txt)
