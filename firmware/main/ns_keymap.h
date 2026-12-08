#pragma once
#include <stdint.h>

/* Navigation/control codes; printable characters remain ASCII. */
#define NS_KEY_ESC 0x1B
#define NS_KEY_BS 0x08
#define NS_KEY_TAB 0x09
#define NS_KEY_ENTER 0x0A
#define NS_KEY_UP 0x11
#define NS_KEY_DOWN 0x12
#define NS_KEY_LEFT 0x13
#define NS_KEY_RIGHT 0x14
#define NS_KEY_DEL 0x7F
#define NS_KEY_FN 0x1C
#define NS_KEY_SHIFT 0x1D
#define NS_KEY_CTRL 0x1E
#define NS_KEY_ALT 0x1F
#define NS_KEY_OPT 0x80

typedef struct {
    uint8_t ch;      /* printable ASCII, or one of NS_KEY_* */
    uint8_t pressed; /* 1 down, 0 up */
    uint8_t fn;      /* Fn held at the time */
} ns_keyev_t;

typedef struct {
    uint8_t fn, shift, ctrl, alt;
} ns_key_state_t;
/* Pure TCA8418 event mapping, shared by firmware and host regression checks. */
int ns_key_decode(ns_key_state_t *state, uint8_t raw, ns_keyev_t *event);

/* When navigation mode is on (menus, no text field), the keys that carry arrow
 * legends - ; , . / - act as Up/Left/Down/Right WITHOUT holding Fn.
 * Fn+key keeps working either way. Turn it off while editing text. */
void ns_key_set_nav(int on);
