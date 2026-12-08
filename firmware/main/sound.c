#include "music.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PCM_RATE 16000
#define BLOCK_FRAMES 256
#define DMA_BLOCKS 9
static float win[256], coeff[16];
static const int freq[16] = {65,  95,  132,  176,  238,  310,  410,  535,
                             700, 915, 1200, 1580, 2080, 2750, 3650, 4900};
static float dc, avg = 12, ceiling = 110, noise = 9, last, fast;
static int cooldown;
static float maxf(float a, float b) {
    return a > b ? a : b;
}
void analyze(const int32_t *data, Sound *o) {
    if (!coeff[0]) {
        for (int j = 0; j < 16; j++)
            coeff[j] = 2 * cosf(6.2831853f * freq[j] / PCM_RATE);
        for (int i = 0; i < 256; i++)
            win[i] = .5f - .5f * cosf(6.2831853f * i / 255);
    }
    float x[256], sum = 0, bin[16];
    int peak = 0;
    for (int i = 0; i < 256; i++) {
        float v = (float)data[i * 2] / 65536.f;
        dc += .012f * (v - dc);
        v -= dc;
        sum += v * v;
        x[i] = v * win[i];
        if (fabsf(v) > peak)
            peak = (int)fabsf(v);
    }
    float rms = sqrtf(sum / 256);
    for (int j = 0; j < 16; j++) {
        float a = 0, b = 0;
        for (int i = 0; i < 256; i++) {
            float z = x[i] + coeff[j] * a - b;
            b = a;
            a = z;
        }
        bin[j] = sqrtf(maxf(0, a * a + b * b - coeff[j] * a * b)) / 64.f;
    }
    float low = (bin[0] + bin[1] + bin[2] + bin[3]) * .25f;
    noise += (rms - noise) * (rms < noise ? .08f : .00065f);
    float floorv = maxf(2, noise * 1.30f);
    float power = maxf(0, rms - floorv);
    ceiling = maxf(12, maxf(ceiling * .991f, power));
    float kick = low + .24f * power;
    fast += .55f * (kick - fast);
    o->hit = o->hit * 90 / 100;
    if (cooldown > 0)
        cooldown--;
    if (!cooldown && power > maxf(3, noise * .55f) && fast > avg * 1.52f + 1.0f &&
        kick > last * 1.08f) {
        o->hit = 100;
        cooldown = 12;
        o->beats++;
    }
    last = kick;
    avg += .052f * (fast - avg);
    o->level = (int)(100 * power / ceiling);
    o->bass = (int)fminf(100, low * 100 / ceiling);
    for (int j = 0; j < 16; j++) {
        int a = (int)fminf(100, 95 * sqrtf(maxf(0, bin[j] - floorv * .23f) / ceiling));
        o->band[j] = a > o->band[j] ? a : o->band[j] * 87 / 100;
    }
    o->blocks++;
    o->peak = peak;
}
#ifndef HOST
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static i2c_master_dev_handle_t codec;
static i2s_chan_handle_t tx_channel;
#include "esp_attr.h"
static rmt_channel_handle_t led;
static rmt_encoder_handle_t encoder;
#include "sync.inc"
static volatile bool monitoring;
static volatile unsigned missed;
static bool IRAM_ATTR tx_overflow(i2s_chan_handle_t chan, i2s_event_data_t *ev, void *arg) {
    portENTER_CRITICAL_ISR(&guard);
    expired_frames += BLOCK_FRAMES;
    if (monitoring)
        missed++;
    portEXIT_CRITICAL_ISR(&guard);
    return false;
}
void monitor_tx(bool active) {
    monitoring = active;
}
void reset_tx_stats(void) {
    monitoring = false;
    missed = 0;
    portENTER_CRITICAL(&guard);
    scheduled = late_max = pulses = dropped = errors = late_total = flashes = 0;
    portEXIT_CRITICAL(&guard);
}
int tx_drops(void) {
    return (int)missed;
}
#include "codec.inc"
void sound_init(Studio *s) {
    rmt_tx_channel_config_t lc = {.gpio_num = 21,
                                  .clk_src = RMT_CLK_SRC_DEFAULT,
                                  .resolution_hz = 10000000,
                                  .mem_block_symbols = 48,
                                  .trans_queue_depth = 1};
    rmt_bytes_encoder_config_t ec = {.bit0 = {.level0 = 1, .duration0 = 3, .level1 = 0, .duration1 = 9},
                                     .bit1 = {.level0 = 1, .duration0 = 8, .level1 = 0, .duration1 = 4},
                                     .flags.msb_first = 1};
    s->light = rmt_new_tx_channel(&lc, &led) == ESP_OK &&
               rmt_new_bytes_encoder(&ec, &encoder) == ESP_OK && rmt_enable(led) == ESP_OK;
    if (!s->light)
        led = NULL;
    task_ok = xTaskCreatePinnedToCore(sync_task, "beat_sync", 3072, NULL, 7, NULL, 0) == pdPASS;
    if (!task_ok)
        s->light = false;
    i2c_master_bus_handle_t bus;
    const i2c_device_config_t cfg = {.device_address = 0x18, .scl_speed_hz = 100000};

    s->codec = i2c_master_get_bus_handle(I2C_NUM_1, &bus) == ESP_OK &&
               i2c_master_bus_add_device(bus, &cfg, &codec) == ESP_OK && codec_init() == ESP_OK &&
               i2s_init() == ESP_OK;
}
#endif

#ifndef HOST
static int hz, phase, used, gain_q15;
static int32_t block[512];
static Sound envelope;
void silence(void) {
    monitoring = false;
    if (hz) {
        codec_write(0x31, 0x60);
        i2s_channel_disable(tx_channel);
    }
    hz = 0;
    phase = used = gain_q15 = 0;
    memset(&envelope, 0, sizeof envelope);
    reset_clock();
    dc = last = fast = 0;
    noise = 9;
    avg = 12;
    ceiling = 110;
    cooldown = 0;
}
bool pcm(const short *p, int n, int channels, int rate, int volume) {
    if (rate < 8000 || rate > 48000 || channels < 1 || channels > 2 || !tx_channel)
        return false;
    if (rate != hz) {
        silence();
        i2s_std_clk_config_t clock = I2S_STD_CLK_DEFAULT_CONFIG(rate);
        if (i2s_channel_reconfig_std_clock(tx_channel, &clock) != ESP_OK ||
            i2s_channel_enable(tx_channel) != ESP_OK)
            return false;
        hz = rate;
        if (codec_write(0x31, 0) != ESP_OK)
            return false;
    }
    // ES8311 has a mono DAC. Sum both inputs with 6 dB headroom, then
    // ramp gain in the wide I2S word to retain detail at low listening levels.
    int target = (volume * 32768 + 50) / 100;
    int ramp = 32768 / (rate / 160);
    int32_t chunk[256];
    while (n) {
        int m = n > 128 ? 128 : n, mark = 0;
        for (int i = 0; i < m; i++, p += channels) {
            int a = p[0], b = p[channels - 1];
            int diff = target - gain_q15;
            gain_q15 += diff > ramp ? ramp : diff < -ramp ? -ramp : diff;
            chunk[2 * i] = chunk[2 * i + 1] = (a + b) * gain_q15;
            phase += 16000;
            while (phase >= rate) {
                phase -= rate;
                block[2 * used] = (a + b) * 32768;
                if (++used == 256) {
                    used = 0;
                    analyze(block, &envelope);
                    mark = i + 1;
                }
            }
        }
        size_t sent = 0;
        if (i2s_channel_write(tx_channel, chunk, m * 8, &sent, 200) != ESP_OK || sent != m * 8)
            return false;
        if (mark)
            send_cue(envelope, rate, mark);
        written_frames += m;
        monitoring = true;
        n -= m;
    }
    return true;
}
#endif
