# Build and test

## Firmware

Use the [ESP-IDF 5.5 tools for ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/get-started/index.html). Open an activated ESP-IDF shell. The repository contains generated animation and palette tables, the decoder and the demo assets. You can build without the desktop media tools.

```sh
git clone --branch v1.6.0 https://github.com/nullspinach/Side-A.git
cd Side-A/firmware
idf.py set-target esp32s3
idf.py build
```

For a new device, read [backup and boot mode](install.md) before writing. From `firmware` run `idf.py -p COM7 flash` with the correct port. This writes the bootloader, partition table, OTA selection and application. Existing NVS contents can survive a source flash. The merged release image also writes the gaps between components, including NVS.

To reproduce the merged layout with the ESP-IDF 5.5 esptool 4 environment, run from `firmware/build` after building.

```sh
python -m esptool --chip esp32s3 merge_bin -o Side-A-v1.6.0-ADV.bin "@flash_args"
```

The generated `flash_args` selects the bootloader at `0x0`, partition table at `0x8000`, initial OTA data at `0xf000` and application at `0x20000`. The [partition table](../firmware/partitions.csv) reserves two 3 MiB app slots. The second is spare on a clean install. The console command `old-firmware` selects slot zero on the original development setup and cannot recover a previous installation from a fresh flash.

## Audio to pixels

```text
microSD → MP3 decoder / PCM reader → packet queue → I2S → ES8311
                                                    │
                                      16 kHz analysis copy
                                                    │
                                     16 bands + onset timing
                                          ├── RGB LED
                                          ├── dance phase
                                          └── spectrum + cover
```

Files below are in [firmware/main](../firmware/main).

| Files | Responsibility |
| --- | --- |
| `main.c`, `ns_keymap.c` | Screen state, keys, held-arrow seek, settings, four-beat animation phase and USB commands |
| `board.c`, `codec.inc` | Display, keyboard, SD, LED and ES8311 setup |
| `library.c`, `motion.inc` | Discovery, ID3 parsing, JPEG art and the bounded MJPG reader |
| `player.c` | SD decode worker, seek index and audio output worker on core 1 |
| `sound.c`, `sync.inc` | Mono mix, volume ramp, analysis and timing against I2S DMA progress |
| `art.c`, `intro.inc`, `buddy.c`, `dance.inc` | Five 27-row display stripes, startup, character and footwork |

Visual onsets are estimates. A four-beat phase follows the track, correcting gradually on attacks. The automatic selector uses bass, treble and level to choose expressions. Every fifth phrase revisits the original character set.

## Host checks

From the repository root with Python 3.9+ and GCC on PATH, run `python tests/run.py`. The runner uses temporary files, needs no board and compares regenerated tables to the checked-in versions. Set `CC` to use a different compatible C compiler.

To edit the data, run `python tools/generate_moves.py` or `python tools/palettes.py`. Update [the movement index](Performances.txt) from the stdout of `tests/proof.c` and [the color list](Colors.txt) from the palette generator when changing names.

`tools/neon.py` synthesizes Neon Run as `neon.wav` in the current folder and needs NumPy. The bundled MP3 also has tags and JPEG art. To regenerate the flower animation, use a shell with binary redirection such as Bash or PowerShell 7.4+.

```sh
gcc -O2 tools/testclip.c -lm -o garden
./garden > garden.rgb
ffmpeg -f rawvideo -pixel_format rgb24 -video_size 168x168 -framerate 10 -i garden.rgb -vf "scale=84:84:flags=lanczos,format=yuvj420p" -c:v mjpeg -huffman default -q:v 4 -f mjpeg testclip.mjpg
```

## What was tested

| Check | Result |
| --- | --- |
| Host renderer | 28,000 guarded frames, 16,000 cover/title/transport comparisons, 400 distinct animated sequences, 100 palettes and four motion modes |
| Audio arithmetic | 29,694 boundary combinations plus gain ramps at six sample rates |
| Synthetic beat test | 192 of 192 kick onsets at 80–180 BPM. Worst detected window-center error was 11.25 ms. Recorded music varies. |
| Desktop converter | A generated 80-second input produced 800 frames at 10 fps. A separate still produced a matching baseline JPG. |
| Development ADV | A 44.1 kHz SD sample produced 27 detected attacks and 27 Beat LED sends with zero dropped cues or I2S overflows. Mean task wake-up delay was 1.648 ms. This measures software scheduling only. |
| Built-in motion clip on ADV | 144 decoded frames, three wraps and zero decoder errors. Tempo requested 70–113 ms intervals in this run. |

The release image was rebuilt from the public tree and checked against the build components. The board measurements came from the development build. A clean install of the merged image, physical LED-to-speaker timing and simultaneous playback of external MJPG and audio from a user's card still need hardware verification.

The [previews](../previews) use host-rendered frames. The older [layout comparison](../previews/Side-A-1.5.mp4) shows the player with and without artwork. The [four-way comparison](../previews/Cover-effects.mp4) adds labels for each mode.

## On-device check

Open the USB Serial/JTAG console with newline termination. Send `status` for peripherals and playback, `stats` for audio, `sync` for LED timing, `video` for frame counters, `dance` for the current routine and `colors` for the palette. With playback stopped, `demo` writes `/NEONRUN.MP3` to the card if absent.

For an SD stress test, play the release demo with M set to Auto. Let it loop, cycle P, switch to Still, then Off. Compare sound and the counters before and after each switch. When reporting a problem, include the firmware version, SD card type, file format, sample rate and exact keys pressed. Redact private paths and leave personal recordings out of reports.
