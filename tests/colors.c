#include "music.h"
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
Studio ui;
Track tracks[LIMIT];
static uint16_t screen[135][240], ref[135][240];
static void render(void) {
    for (int y = 0; y < 135; y += 27) {
        uint16_t frame[6482];
        frame[0] = frame[6481] = 0xabab;
        paint(&ui, y, frame + 1);
        assert(frame[0] == 0xabab && frame[6481] == 0xabab);
        memcpy(screen[y], frame + 1, 12960);
    }
}
static uint64_t hash(void) {
    uint64_t h = 5441;
    for (int y = 0; y < 135; y++)
        for (int x = 0; x < 240; x++)
            h = h * 33 + screen[y][x];
    return h;
}
int main(void) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    ui.count = 5;
    ui.seconds = 19;
    ui.total = 33;
    ui.sd = ui.playing = true;
    tracks[0].title = "Neon Run";
    tracks[0].artist = "Nullspinach";
    tracks[0].path = "/sd/Neon Run.mp3";
    ui.pose = 101;
    ui.kick_ms = 70;
    ui.beat_phase = 1500;
    ui.audio.beats = 8;
    ui.audio.level = 62;
    for (int i = 0; i < 16; i++)
        ui.audio.band[i] = ((i + 4) * 37) % 92;
    uint64_t hashes[100];
    for (int i = 0; i < 100; i++) {
        ui.theme = i;
        ui.screen = LIVE;
        render();
        hashes[i] = hash();
        for (int k = 0; k < i; k++)
            assert(hashes[k] != hashes[i] && strcmp(theme_name(i), theme_name(k)));
        if (i == 0 || i == 36 || i == 77 || i == 99)
            fwrite(screen, 1, sizeof screen, stdout);
        ui.screen = COLORS;
        ui.choice = i;
        render();
        if (i == 0 || i == 99)
            fwrite(screen, 1, sizeof screen, stdout);
    }
    ui.screen = LIVE;
    ui.theme = 0;
    ui.cover = ui.clip = 1;
    for (int i = 0; i < 7056; i++)
        ui.art[i] = i * 373;
    ui.fx = 0;
    cover_effect(&ui);
    render();
    memcpy(ref, screen, sizeof ref);
    for (int i = 0; i < 4; i++) {
        ui.fx = i;
        ui.kick_ms = 0;
        ui.period_ms = 500;
        int lo = cover_effect(&ui);
        render();
        assert((ui.zoom > 0) == (i == 1));
        assert((ui.glow > 0) == (i == 1 || i == 2));
        assert((screen[19][8] != ref[19][8]) == (i == 1));
        assert((screen[18][8] != ref[18][8]) == (i == 1 || i == 2));
        assert(!memcmp(screen[110], ref[110], 25 * 240 * 2));
        ui.kick_ms = 280;
        int hi = cover_effect(&ui);
        assert(i == 3 ? hi > lo : hi == 100 && lo == 100);
        assert(!ui.glow && !ui.zoom);
    }
    fprintf(stderr, "100 palettes, 100 browser views, 4 clip modes verified.\n");
}
