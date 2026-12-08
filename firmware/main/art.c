#include "music.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
void headset(int lift, int tint);
static const uint8_t font[128][7] = {
#include "letter.inc"
};
static const uint8_t tiny[][8] = {
#include "font.inc"
};
#define C(r, g, b) (((r & 248) << 8) | ((g & 252) << 3) | (b >> 3))
typedef struct {
    const char *name, *family;
    uint16_t accent, counter, mid, dim, ground, paper;
} Palette;
static const Palette colors[COLOR_COUNT] = {
#include "palettes.inc"
};
static int selected(const Studio *v) {
    return v->screen == COLORS ? v->choice : v->theme;
}
static const Palette *palette_for(int id) {
    return colors + ((unsigned)id < COLOR_COUNT ? id : 0);
}
const char *theme_name(int id) {
    return id == FROM_ART ? "Cover color" : palette_for(id)->name;
}
uint16_t theme_color(const Studio *v) {
    int id = selected(v);
    if (id == FROM_ART && v->accent) {
        unsigned c = v->accent, r = c >> 11, g = (c >> 5) & 63, b = c & 31;
        if (2 * r + 3 * g + b < 119) {
            r = (r + 31) / 2;
            g = (g + 63) / 2;
            b = (b + 31) / 2;
        }
        return (r << 11) | (g << 5) | b;
    }
    return palette_for(id)->accent;
}
static uint16_t *buf, A, H, M, D, B, W;
static int top, left, right, clip_y, clip_end = 135;
static const Studio *s;
static void box(int x, int y, int w, int h, uint16_t ink) {
    int a = x < left ? left : x, b = x + w > right ? right : x + w;
    if (a >= b)
        return;
    int end = y + h > top + 27 ? top + 27 : y + h;
    if (end > clip_end)
        end = clip_end;
    if (y < clip_y)
        y = clip_y;
    for (int j = y < top ? top : y; j < end; j++) {
        uint16_t *p = buf + (j - top) * 240 + a;
        for (int i = a; i < b; i++)
            *p++ = ink;
    }
}
static void line(int x, int y, int u, int v, int z, int c) {
    int dx = abs(u - x), dy = -abs(v - y), sx = x < u ? 1 : -1, sy = y < v ? 1 : -1, err = dx + dy;
    for (;;) {
        box(x, y, z, z, c);
        if (x == u && y == v)
            break;
        int e = 2 * err;
        if (e >= dy) {
            err += dy;
            x += sx;
        }
        if (e <= dx) {
            err += dx;
            y += sy;
        }
    }
}
static void disk(int x, int y, int r, int c) {
    for (int j = top; j < top + 27; j++) {
        int a = j - y;
        if (abs(a) <= r) {
            int k = sqrtf(r * r - a * a);
            box(x - k, j, k * 2 + 1, 1, c);
        }
    }
}
static void star(int x, int y, int n, int c) {
    box(x - n, y, n * 2 + 1, 1, c);
    box(x, y - n, 1, n * 2 + 1, c);
    if (n >= 4)
        box(x - 1, y - 1, 3, 3, c);
}
static void type(int x, int y, const char *str, int z, int h, int c, int slant) {
    for (; *str && x < right; str++, x += 6 * z) {
        int ch = toupper((unsigned char)*str);
        if (ch > 126 || ch < 32)
            ch = '?';
        if (x + 7 * z < left)
            continue;
        for (int i = 0; i < 7; i++) {
            int off = slant ? (6 - i) * z / 3 : 0;
            for (int j = 0; j < 5; j++)
                if (font[ch][i] & (16 >> j))
                    box(x + j * z + off, y + i * h, z + (z > 1 && slant), h, c);
            if (!font[ch][0] && !font[ch][1] && ch != ' ' && ch != '.' && ch != '-') {
                for (int j = 0; j < 7; j++)
                    if (tiny[ch - 32][i] & (1 << j))
                        box(x + j * z, y + i * h, z, h, c);
            }
        }
    }
}
static void text(int x, int y, const char *str, int c) {
    type(x, y, str, 1, 1, c, 0);
}
static void scroll(int x, int y, int w, const char *s1, int z, int h, int c) {
    left = x;
    right = x + w;
    int len = strlen(s1) * 6 * z;
    int off = (len > w) ? (s->ms / 65) % (len + 26) : 0;
    type(x - off, y, s1, z, h, c, z > 1);
    if (off)
        type(x - off + len + 26, y, s1, z, h, c, z > 1);
    left = 0;
    right = 240;
}
static void meter(int x, int y, int w, int h) {
    for (int i = 0; i < 16; i++) {
        int v = 1 + s->audio.band[i] * h / 100;
        int u = x + i * w / 16;
        box(u, y - v, w / 16 - 1, v, i < 4 ? H : A);
        box(u, y - v - 2, w / 16 - 1, 1, W);
    }
}
static void titlebar(const char *name) {
    box(0, 0, 240, 19, A);
    type(7, 6, name, 1, 1, B, 1);
    text(190, 6, "NS / 01", B);
}
#define PI 3.14159265
static uint16_t pet[900];
static float ease(float x) {
    return x * x * (3 - 2 * x);
}
static float clamp(float x) {
    return x < 0 ? 0 : x > 1 ? 1 : x;
}
static void note2(int x, int y, int c) {
    box(x, y, 2, 8, c);
    box(x, y, 5, 2, c);
    box(x + 4, y + 2, 2, 2, c);
    box(x - 3, y + 6, 4, 3, c);
}
static void seek_bar(void) {
    int pos = s->target, limit = s->total;
    char str[32];
    snprintf(str, sizeof str, "%s %d:%02d", s->seeking > 0 ? ">>" : "<<", pos / 60, pos % 60);
    box(0, 110, 240, 25, B);
    text(6, 119, str, A);
    box(70, 121, 162, 3, D);
    int w = limit > 0 ? pos * 162 / limit : 0;
    if (w > 162)
        w = 162;
    box(70, 121, w, 3, A);
    box(68 + w, 118, 5, 9, W);
}
#include "dance.inc"
static void render(void) {
    prepare_move();
    const int cx = 8, cy = 19;
    const Track *song = s->count ? tracks + s->current : NULL;
    char seq[16];
    snprintf(seq, sizeof seq, "%02d/%02d", s->count ? (s->current + 1) % 1000 : 0, s->count % 1000);
    if (!move.hang) {
        box(8, 6, 4, 7, A);
        box(14, 6, 2, 7, A);
        text(20, 6,
             s->paused        ? "PAUSE"
             : s->shuffle     ? "MIX"
             : s->repeat == 1 ? "LOOP"
             : s->repeat == 2 ? "ALL"
                              : "SIDE A",
             W);
        text(59, 6, seq, C(168, 168, 183));
    }
    if (s->cover) {
        box(8, 103, 84, 2, M);
        int z = s->clip ? s->zoom : 0;
        for (int row = top; row < top + 27; row++)
            if (row >= cy && row < cy + 84) {
                uint16_t *dst = buf + (row - top) * 240 + cx;
                const uint16_t *src = s->art + (z + ((row - cy) * (84 - 2 * z) + 42) / 84) * 84;
                if (!z)
                    memcpy(dst, src, 168);
                else
                    for (int col = 0; col < 84; col++)
                        dst[col] = src[z + (col * (84 - 2 * z) + 42) / 84];
            }
        if (s->clip && s->glow > 0) {
            int n = s->glow > 68 ? 3 : s->glow > 33 ? 2 : 1;
            int c = s->glow > 84 ? W : s->glow > 48 ? A : s->glow > 22 ? M : D;
            box(cx - n, cy - n, 84 + 2 * n, n, c);
            box(cx - n, cy + 84, 84 + 2 * n, n, c);
            box(cx - n, cy, n, 84, c);
            box(cx + 84, cy, n, 84, c);
        }
    }
    text(108, 6, "NULLSPINACH", A);
    box(210, 4, 22, 11, A);
    text(215, 6, "SD", B);
    scroll(105, 19, 130, song ? song->title : "SIDE A", 2, 2, W);
    scroll(108, 35, 125,
           song    ? (*song->artist ? song->artist
                      : song->wav   ? "WAV / SD"
                                    : "MP3 / SD")
           : s->sd ? "ADD SONGS"
                   : "INSERT SD",
           1, 1, H);
    if (song && song->favorite)
        star(192, 9, 3, H);
    for (int i = 0; i < 26; i++) {
        int k = i < 13 ? 12 - i : i - 13;
        int u = 106 + i * 5;
        int dist = abs(u - (int)move.x);
        if (s->cover && dist < 23)
            continue;
        int height = s->cover ? (dist > 39 ? 34 : 2 * (dist - 22)) : 39;
        int h = 1 + s->audio.band[k] * height / 100;
        int floor = s->cover ? 103 : 106;
        box(u, floor - h, 3, h, i < 9 ? M : i < 17 ? A : H);
        box(u, floor - h - 2, 3, 1, i % 3 ? W : A);
    }
    performer();
    box(0, 110, 240, 25, B);
    if (s->seeking) {
        seek_bar();
        return;
    }
    if (s->notice[0]) {
        text(9, 119, s->notice, A);
        return;
    }
    if (!s->playing && !s->seconds) {
        text(8, 119,
             s->count ? "SPACE PLAY    S SEARCH    H KEYS"
             : s->sd  ? "NO TRACKS / ADD MP3 TO MUSIC"
                      : "INSERT SD AND RESTART",
             A);
        return;
    }
    char time[24];
    snprintf(time, sizeof time, "%d:%02d", s->seconds / 60, s->seconds % 60);
    text(6, 119, time, W);
    snprintf(time, sizeof time, "%d:%02d", s->total / 60, s->total % 60);
    text(234 - strlen(time) * 6, 119, time, W);
    int pos = 46 + (s->total ? 148 * (s->seconds < s->total ? s->seconds : s->total) / s->total : 0);
    box(46, 122, 148, 2, D);
    box(46, 122, pos - 46, 2, A);
    box(pos - 2, 120, 5, 6, A);
}
#include "intro.inc"
void paint(const Studio *v, int stripe, uint16_t *pixels) {
    s = v;
    buf = pixels;
    top = stripe;
    left = 0;
    right = 240;
    const Palette *pal = palette_for(selected(s));
    A = theme_color(s);
    H = pal->counter;
    M = pal->mid;
    D = pal->dim;
    B = pal->ground;
    W = pal->paper;
    box(0, 0, 240, 135, B);
    int t = s->ms;
    if (s->screen == START) {
        intro(t);
        return;
    }
    if (s->screen == COLORS) {
        int id = s->choice;
        for (int i = 0; i < COLOR_COUNT; i++) {
            int x = 6 + i % 10 * 11, y = 7 + i / 10 * 10;
            box(x, y, 9, 6, colors[i].accent);
            box(x, y + 6, 9, 2, colors[i].counter);
        }
        if (id < COLOR_COUNT) {
            int x = 6 + id % 10 * 11, y = 7 + id / 10 * 10;
            box(x - 2, y - 2, 13, 12, W);
            box(x - 1, y - 1, 11, 10, B);
            box(x, y, 9, 6, A);
            box(x, y + 6, 9, 2, H);
        }
        char title[24];
        snprintf(title, sizeof title, "%03d / 100", id + 1);
        text(124, 8, id == FROM_ART ? "AUTO / ART" : title, A);
        text(124, 21, id == FROM_ART ? "ADAPTIVE" : pal->family, H);
        scroll(123, 34, 114, theme_name(id), 2, 2, W);
        meter(123, 104, 112, 38);
        headset(0, A);
        buddy_render(BUDDY_WINK, s->ms, false, 151, 49, 58, top, buf);
        box(0, 112, 240, 23, D);
        text(6, 116, "ARROWS MOVE   A ART   ENTER SAVE", W);
        text(6, 126, "ESC CANCEL", H);
        return;
    }
    if (s->screen == FACES) {
        prepare_move();
        performer();
        char z[32];
        snprintf(z, sizeof z, "%03d / %03d", s->pose + 1, BUDDY_POSE_COUNT);
        text(120, 13, z, A);
        const char *name = buddy_pose_name(s->pose), *sep = strstr(name, " / ");
        if (sep) {
            char title[26];
            snprintf(title, sizeof title, "%.*s", (int)(sep - name), name);
            text(120, 34, title, W);
            text(120, 48, sep + 3, H);
        } else
            scroll(120, 34, 116, name, 1, 1, W);
        text(120, 73, ", / CLIP  ; . MOVE", W);
        text(120, 89, "ENTER LOCK", A);
        text(120, 105, "Z AUTO   ESC BACK", W);
        return;
    }
    if (s->screen == FULL) {
        meter(0, 130, 240, 60);
        prepare_move();
        performer();
        text(5, 5, buddy_pose_name(s->pose), A);
        if (s->seeking)
            seek_bar();
        return;
    }
    if (s->screen == HELP) {
        titlebar("SIDE A / MENU");
        const char *lines[] = {"R  LIBRARY",   "S  SEARCH", "G  FAVORITES",
                               "E  400 MOVES", "   PLAYER", "D  FULLSCREEN"};
        const char *tips[] = {"SPACE  PLAY",   "M      COVER", ", / TAP-HOLD",
                              "; .    VOLUME", "C      COLOR", "L      LED"};
        for (int i = 0; i < 6; i++) {
            int y = 25 + i * 16;
            if (i == s->menu) {
                box(3, y - 3, 117, 14, D);
                text(7, y, ">", A);
            }
            text(18, y, lines[i], i == s->menu ? A : W);
            text(134, y, tips[i], H);
        }
        text(7, 123, "ARROWS MOVE    ENTER OPEN    ESC BACK", W);
        return;
    }
    if (s->screen == SEARCH || s->screen == RESULTS) {
        titlebar(s->screen == SEARCH ? "SEARCH / ENTER PLAY" : s->mode ? "FAVORITES" : "SD / LIBRARY");
        char z[32];
        snprintf(z, sizeof z, "%d/%d", s->hits ? s->sel + 1 : 0, s->hits);
        if (s->screen == SEARCH) {
            box(4, 21, 232, 15, D);
            int len = strlen(s->query);
            text(9, 25, len ? s->query + (len > 34 ? len - 34 : 0) : "TITLE / ARTIST / FOLDER", W);
        } else
            text(8, 25, s->notice[0] ? s->notice : "ENTER PLAY   Q NEXT   F LIKE", A);
        if (!s->hits) {
            text(10, 62, "NO MATCHES", H);
            return;
        }
        for (int k = 0; k < 4; k++) {
            int i = s->sel / 4 * 4 + k;
            if (i >= s->hits)
                break;
            Track *song = &tracks[s->index[i]];
            int y = 38 + 20 * k;
            bool here = s->sel == i;
            if (here)
                box(3, y, 234, 19, D);
            text(8, y + 6, song->favorite ? "+" : here ? ">" : "-", song->favorite ? H : A);
            if (here)
                scroll(20, y + 1, 212, song->title, 1, 1, A);
            else {
                right = 232;
                text(20, y + 1, song->title, W);
                right = 240;
            }
            right = 231;
            text(20, y + 10, *song->artist ? song->artist : song->path + 4, H);
            right = 240;
        }
        text(7, 123, z, W);
        text(65, 123, "; . ROW   , / PAGE   ESC BACK", W);
        return;
    }
    render();
}
