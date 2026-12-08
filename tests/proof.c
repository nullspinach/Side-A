#include "music.h"
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
Studio ui;
Track tracks[LIMIT];
static uint16_t screen[135][240], ref[135][240];
static void render(void) {
    for (int row = 0; row < 135; row += 27) {
        uint16_t stripe[6482];
        stripe[0] = stripe[6481] = 0xbabe;
        paint(&ui, row, stripe + 1);
        assert(stripe[0] == 0xbabe && stripe[6481] == 0xbabe);
        memcpy(screen[row], stripe + 1, 12960);
    }
}
int main(void) {
    assert(buddy_pose_count() == 400);
    uint64_t hashes[400] = {0}, body[400] = {0};
    ui.playing = ui.sd = ui.cover = true;
    ui.count = 1;
    ui.total = 240;
    ui.seconds = 41;
    ui.screen = LIVE;
    tracks[0].title = "Test";
    tracks[0].artist = "Artist";
    tracks[0].path = "/sd/test.mp3";
    for (int j = 0; j < 7056; j++)
        ui.art[j] = j * 7963;
    render();
    memcpy(ref, screen, sizeof ref);
    for (int id = 0; id < 400; id++) {
        ui.pose = id;
        int diff = 0;
        uint16_t first[900], a[900];
        for (int j = 0; j < 40; j++) {
            sprite30(id, j * 55, a);
            if (!j)
                memcpy(first, a, sizeof a);
            else if (memcmp(first, a, sizeof a))
                diff++;
            for (int k = 0; k < 900; k++)
                hashes[id] = hashes[id] * 1099511628211ull + a[k];
            ui.beat_phase = j * 100;
            ui.pose_ms = j * 50;
            ui.kick_ms = (j % 10) * 50;
            ui.ms = j * 50;
            ui.audio.level = 72;
            ui.audio.hit = 100 - j % 10 * 10;
            for (int k = 0; k < 16; k++)
                ui.audio.band[k] = (j * 7 + k * 11) % 100;
            ui.screen = LIVE;
            ui.cover = true;
            render();
            for (int y = 19; y < 103; y++)
                assert(!memcmp(screen[y] + 8, ui.art + (y - 19) * 84, 168));
            for (int y = 0; y < 43; y++)
                assert(!memcmp(screen[y] + 104, ref[y] + 104, 136 * 2));
            assert(!memcmp(screen[110], ref[110], 240 * 25 * 2));
            for (int y = 43; y < 109; y += 2)
                for (int x = 96; x < 240; x += 2)
                    body[id] = body[id] * 1099511628211ull + screen[y][x];
            if (j % 4 == 0) {
                ui.cover = false;
                render();
                ui.screen = FACES;
                render();
                ui.screen = FULL;
                render();
            }
        }
        if (!diff) {
            fprintf(stderr, "No motion %d\n", id);
            return 3;
        }
        for (int k = 0; k < id; k++) {
            if (hashes[k] == hashes[id] || body[k] == body[id]) {
                fprintf(stderr, "Duplicate %d %d sprite=%d body=%d\n", id, k, hashes[k] == hashes[id],
                        body[k] == body[id]);
                return 2;
            }
        }
        printf("%03d   %s\n", id + 1, buddy_pose_name(id));
    }
    fprintf(stderr, "400 distinct moving sprites and performances, 16000 cover/title/transport "
                    "comparisons and 28000 guarded frames passed.\n");
}
