#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>
static int gain_q15;
static int32_t mix(int a, int b, int rate, int volume) {
    int32_t chunk[2];
    int i = 0;
    int target = (volume * 32768 + 50) / 100;
    int ramp = 32768 / (rate / 160);
    int diff = target - gain_q15;
    gain_q15 += diff > ramp ? ramp : diff < -ramp ? -ramp : diff;
    chunk[2 * i] = chunk[2 * i + 1] = (a + b) * gain_q15;

    assert(chunk[0] == chunk[1]);
    return chunk[0];
}
int main(void) {
    int rates[] = {8000, 16000, 22050, 32000, 44100, 48000};
    int values[] = {-32768, -32767, -1, 0, 1, 32766, 32767};
    int n = 0;
    for (int r = 0; r < 6; r++) {
        for (int l = 0; l < 7; l++)
            for (int j = 0; j < 7; j++)
                for (int v = 0; v <= 100; v++) {
                    int a = values[l], b = values[j];
                    gain_q15 = (v * 32768 + 50) / 100;
                    int32_t result = mix(a, b, rates[r], v);
                    int64_t ref = ((int64_t)a + b) * gain_q15;
                    assert(ref >= INT32_MIN && ref <= INT32_MAX && ref == result);
                    assert(result == mix(b, a, rates[r], v));
                    n++;
                }
        gain_q15 = 0;
        int prev = 0;
        for (int j = 0; j < rates[r] / 100; j++) {
            int sample = mix(32767, 32767, rates[r], 100);
            assert(sample >= prev);
            prev = sample;
        }
        assert(prev == 32767 * 65536);
        for (int j = 0; j < rates[r] / 100; j++) {
            int sample = mix(32767, 32767, rates[r], 0);
            assert(sample <= prev);
            prev = sample;
        }
        assert(prev == 0);
    }
    printf("%d mix boundary tests plus gain ramps at six sample rates passed\n", n);
}
