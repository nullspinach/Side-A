#include "ns_keymap.h"

static const uint8_t LOWER[4][14] = {
    {'\x1b', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b'},
    {'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\\'},
    {NS_KEY_FN, NS_KEY_SHIFT, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '\n'},
    {NS_KEY_CTRL, NS_KEY_OPT, NS_KEY_ALT, 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', ' '}};
static const uint8_t UPPER[4][14] = {
    {'\x1b', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b'},
    {'\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '|'},
    {NS_KEY_FN, NS_KEY_SHIFT, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '\n'},
    {NS_KEY_CTRL, NS_KEY_OPT, NS_KEY_ALT, 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', ' '}};

static int s_nav = 1;
void ns_key_set_nav(int on) {
    s_nav = on ? 1 : 0;
}

int ns_key_decode(ns_key_state_t *s, uint8_t raw, ns_keyev_t *e) {
    if (!s || !e)
        return 0;
    unsigned k = raw & 0x7f;
    if (!k)
        return 0;
    --k;
    unsigned r = k / 10, c = k % 10;
    if (r >= 7 || c >= 8)
        return 0;
    unsigned col = r * 2 + (c > 3), row = c % 4;
    uint8_t down = !!(raw & 0x80);
    uint8_t base = LOWER[row][col];
    uint8_t out = s->shift ? UPPER[row][col] : base;
    switch (base) {
    case NS_KEY_FN:
        s->fn = down;
        break;
    case NS_KEY_SHIFT:
        s->shift = down;
        break;
    case NS_KEY_CTRL:
        s->ctrl = down;
        break;
    case NS_KEY_ALT:
        s->alt = down;
        break;
    default:
        break;
    }
    /* Physical navigation must work with Shift held as well. */
    if (s->fn || (s_nav && !s->alt)) {
        if (base == ';')
            out = NS_KEY_UP;
        else if (base == '.')
            out = NS_KEY_DOWN;
        else if (base == ',')
            out = NS_KEY_LEFT;
        else if (base == '/')
            out = NS_KEY_RIGHT;
    }
    e->ch = out;
    e->pressed = down;
    e->fn = s->fn;
    return 1;
}
