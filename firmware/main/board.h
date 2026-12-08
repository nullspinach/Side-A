#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#define SCREEN_W 240
#define SCREEN_H 135
#define STRIPE_H 27

typedef enum {
    KEY_NONE,
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_ENTER,
    KEY_BACK,
    KEY_SCAN,
    KEY_SCAN_ACTIVE,
    KEY_FILTER,
    KEY_AP,
    KEY_USB,
} deck_key_t;

esp_err_t display_init(void);
esp_err_t display_stripe(int y, const uint16_t *pixels);
esp_err_t display_blackout(void);
esp_err_t keyboard_init(void);
// Positive presses, negative left/right releases, zero when empty.
int keyboard_next(void);

/* Diagnostics for the key-test page: raw TCA8418 event (bit7 = pressed) and
 * the last decoded key. Used to verify the matrix table on real hardware. */
uint8_t keyboard_last_event(void);
unsigned keyboard_recent(uint8_t *out, unsigned max);
unsigned keyboard_event_count(void);
deck_key_t keyboard_last_key(void);
esp_err_t board_sd_mount(void);
