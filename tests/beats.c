// Host check for the exact detector used in the I2S writer.
#include "music.h"
#include <stdlib.h>
#include <math.h>
#include <assert.h>
int main(int argc, char **argv) {
    int bpm = argc > 1 ? atoi(argv[1]) : 120;
    assert(bpm > 0 && bpm <= 240);
    int spacing = 960000 / bpm;
    int32_t buf[512];
    Sound a = {0};
    int count = 0, previous = 0, worst = 0;
    for (int n = 0; n < spacing * 32 + 24000; n += 256) {
        for (int i = 0; i < 256; i++) {
            int j = n + i - 16000, dt = j < 0 ? 2000 : j % spacing;
            double amp = dt < 1400 ? exp(-dt / 330.) * sin(6.2831853 * 92 * dt / 16000.) : 0;
            if (j >= spacing * 32)
                amp = 0;
            buf[2 * i] = buf[2 * i + 1] = (int32_t)(amp * 1100000000);
        }
        analyze(buf, &a);
        if (a.beats != previous) {
            int offset = abs(n + 128 - 16000 - count * spacing);
            if (offset > worst)
                worst = offset;
            previous = a.beats;
            count++;
        }
    }
    printf("%d BPM: %d/32 onsets, maximum window-center error %.2f ms\n", bpm, count, worst / 16.);
    assert(count == 32 && worst < 2 * 256);
}
