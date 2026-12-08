# Installing Side A

Use an **M5Stack Cardputer-ADV (K132-Adv, ESP32-S3, 8 MB flash)** and a USB-C data cable. The original Cardputer and Cardputer v1.1 have different hardware. Check the [M5Stack board guide](https://docs.m5stack.com/en/core/Cardputer-Adv) before flashing.

> [!WARNING]
> The full image replaces your bootloader, partition table, boot selection and application. It also clears saved settings in the NVS area. Back up your device first, even if you have another app in a second slot. Keep the backup private. It can contain credentials. Do not use this procedure on a device with flash encryption or secure boot enabled.

## 1. Download

From [v1.6.0](https://github.com/nullspinach/Side-A/releases/tag/v1.6.0), get **Side-A-v1.6.0-ADV.bin** and **SHA256SUMS**. The BIN is a complete image for offset `0x0`. The source ZIP is for building. The demo ZIP goes on the card.

Check the BIN against the matching line in SHA256SUMS. In PowerShell run `Get-FileHash .\Side-A-v1.6.0-ADV.bin -Algorithm SHA256`. On Linux use `sha256sum Side-A-v1.6.0-ADV.bin` or on macOS use `shasum -a 256 Side-A-v1.6.0-ADV.bin`. Stop if the digits differ, ignoring letter case.

## 2. Connect the ADV

Power off and remove the microSD. Hold **G0** while connecting USB-C, then release G0 after the board powers up. Close any serial monitor. Find the port in Device Manager on Windows, or look for the new `/dev/ttyACM*` or `/dev/cu.usbmodem*` device on Linux or macOS.

Open a terminal in the download folder. Use Python 3 in a virtual environment and [esptool 4](https://docs.espressif.com/projects/esptool/en/release-v4/esp32s3/esptool/basic-commands.html) for the commands below. Substitute your port for `COM7` everywhere. Use `python3` if that is your interpreter name.

```sh
python -m pip install "esptool>=4.8,<5"
python -m esptool --chip esp32s3 --port COM7 flash_id
```

Confirm the chip and 8 MB flash size. Enter download mode again if the port disappears after a reset.

## 3. Back up, then write

Choose a new filename for each backup. Save the whole 8 MB before writing.

```sh
python -m esptool --chip esp32s3 --port COM7 read_flash 0x0 0x800000 before-side-a.bin
```

Check the backup is **8,388,608 bytes** and keep it somewhere safe. When ready to replace the firmware, run this command and wait for the hash verification to finish.

```sh
python -m esptool --chip esp32s3 --port COM7 write_flash 0x0 Side-A-v1.6.0-ADV.bin
```

Do not put the merged BIN in an OTA slot. There is no separate erase step. For the source route see [Build and test](development.md).

## 4. Play the demo

1. With the board off, copy the extracted `Music` folder from **Side-A-demo.zip** onto a FAT32 card. If you already have that folder, add only the two files inside it. Avoid overwriting your own tracks.
2. Insert the card and power on normally without holding G0. After the intro, press **S**, type `neon` and press **Enter**. Volume starts at 14%.
3. Press **M** until Auto is selected. **P** changes the cover effect. **Y** temporarily replaces the track’s cover with the built-in test clip.

## Recovery

- **No connection** — Check the data cable, close other serial apps and repeat G0 with the switch off. Recheck the port after reconnecting.
- **Chip or flash size differs** — Stop and verify the model.
- **Stuck after flashing** — Disconnect USB and boot normally. Verify the download and make sure the full image was written to zero.
- **Return to your previous setup** — Enter download mode and restore your own verified 8 MB backup to the same board. This replaces everything currently in flash, including Side A settings.

```sh
python -m esptool --chip esp32s3 --port COM7 write_flash 0x0 before-side-a.bin
```

For a stock recovery image, see M5Stack’s [factory firmware and EasyLoader links](https://docs.m5stack.com/en/core/Cardputer-Adv).
