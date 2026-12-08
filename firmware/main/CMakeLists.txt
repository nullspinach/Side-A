idf_component_register(
    SRCS "main.c" "board.c" "buddy.c" "buddy_pack.c" "ns_keymap.c"
         "sound.c" "art.c" "player.c" "library.c"
    INCLUDE_DIRS "."
    EMBED_FILES "neon.mp3" "testclip.mjpg"
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_spi esp_lcd esp_timer
                  nvs_flash app_update esp_driver_rmt esp_driver_sdspi fatfs
                  esp_driver_i2s esp_driver_usb_serial_jtag esp_rom
)
