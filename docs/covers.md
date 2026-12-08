# Making a sleeve

Only the extension changes. Keep the song and its cover in the same directory.

```text
Music/
  Night Bus.mp3
  Night Bus.mjpg
  Night Bus.jpg
  Coast/
    01 Arrival.wav
    02 Platform.wav
    cover.jpg
```

Here **Night Bus** gets a moving sleeve in Auto and a still in Still mode. Both tracks in **Coast** share a picture. Without artwork, the character gets more room.

## Windows

1. Download **Side-A-cover-tools.zip** from the [release](https://github.com/nullspinach/Side-A/releases/tag/v1.6.0) and extract it, or open [tools](../tools). Install [Python 3](https://www.python.org/downloads/) with Tk and [FFmpeg](https://ffmpeg.org/download.html). Put `ffmpeg.exe` beside the launcher or on PATH. Test with `python -m tkinter` and `ffmpeg -version`.
2. Double-click **ADV Cover Maker.cmd** or drop a picture or video and the corresponding MP3 or WAV onto it. Choose the song to set the destination folder and filename. Without a song, the output follows the source name.
3. Check the preview. The default center crop fills the square. **Fit whole frame** adds padding instead. For video, Start and Length are seconds. **Length 0** uses the rest of the video. For a 1:20 clip starting at zero, expect about 800 frames. A short loop takes less space.
4. Click **Make cover**. The tool checks frame type, dimensions, size and decodability. Move an existing cover before trying again. If the source would be the destination, look in **ADV Covers** and copy the result beside the song.
5. Safely eject the card. Put it back in the powered-off ADV and restart.

The converter reads common image formats including PNG, JPEG, WebP and BMP. Video input depends on your FFmpeg build. Renaming a PNG or an MP4 alone cannot convert it.

## Command line

The same converter runs without the GUI on Windows, macOS and Linux. Run these commands from the repository root with Python 3.9+ and FFmpeg on PATH. The `-x` skips the Windows launcher line.

```sh
python -x "tools/ADV Cover Maker.cmd" --quick "clip.mp4" "Night Bus.mp3"
python -x "tools/ADV Cover Maker.cmd" --quick "photo.png" "Night Bus.mp3"
```

For a timed video excerpt in PowerShell, run `.\tools\Make-Cover.ps1 -Video "clip.mp4" -Song "Night Bus.mp3" -Start 20 -Seconds 6`. This smaller video-only helper defaults to eight seconds and accepts 1–60 seconds. Use the main converter for a full-length clip and frame validation.

## On the player

**M** cycles Auto, Still and Off. Auto tries these in order, stopping at the first usable cover.

1. `Night Bus.mjpg`
2. `Night Bus.jpg`
3. `cover.mjpg` in the album folder
4. Embedded JPEG in an MP3 ID3v2.3 or v2.4 APIC frame
5. `cover.jpg`
6. `folder.jpg`

Still skips the videos. Off hides all art. **Y** toggles the built-in loop on the current song. Tap it again to return to your artwork.

| Press P | What changes |
| --- | --- |
| Plain | Loop at a nominal 10 frames per second |
| Zoom + Rim | Punch in and light the border on attacks |
| Rim | Light the border and keep the picture still within it |
| Tempo | Vary frame spacing from 55 to 165 ms with the estimated pulse |

[See the four modes together with audio](../previews/Cover-effects.mp4). The clip loops independently of the track position. Audio speed stays fixed. Video can skip updates when the player needs more SD bandwidth. It pauses outside the player view.

## File specification

Motion art is a raw sequence of **84 × 84 baseline JPEG** frames, up to **12,288 bytes per frame**. Use MJPEG with default Huffman tables, 4:2:0 chroma, 10 fps and no container or sound. Stills can also be larger baseline JPEGs up to 4096 pixels on each side. The converter gives predictable cropping and faster loading.

If the picture is missing, check the spelling, hidden double extensions, cover mode and whether the test loop is active. If audio stutters, compare Still and Off, then try a faster card or smaller loop.

## Afterglow preview

The [Afterglow motion cover](../previews/Afterglow.mjpg) contains 40 silent JPEG frames. For the release demo, copy it to `Music/Neon Run.mjpg`. Move the existing flower cover to a safe place first. To use the track from the source tree, pair `neon.mp3` with `neon.mjpg` instead. On the player, use M for Auto, P for Zoom + Rim and the Lime palette in C. The preview shows the firmware renderer inside an illustrated enclosure.

To render the sunset yourself, use GCC, FFmpeg and a binary-safe shell such as Bash or PowerShell 7.4+. Run from the repository root.

```sh
gcc -O2 tools/afterglow.c -lm -o afterglow
./afterglow > afterglow.rgb
ffmpeg -n -f rawvideo -pixel_format rgb24 -video_size 168x168 -framerate 10 -i afterglow.rgb -vf "scale=84:84:flags=lanczos,format=yuvj420p" -c:v mjpeg -huffman default -q:v 3 -f mjpeg Afterglow.mjpg
```
