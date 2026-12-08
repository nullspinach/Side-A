// Align each analysis window with the outgoing I2S samples. The driver
// recycles each descriptor after DMA_BLOCKS blocks, dropping an unclaimed
// descriptor on queue overflow. Both clocks use wrapping 32-bit arithmetic.
#include "esp_timer.h"
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t tx_frames, tx_stamp, expired_frames;
static uint32_t written_frames;
static bool IRAM_ATTR on_dma(i2s_chan_handle_t chan, i2s_event_data_t *evt, void *ctx) {
    portENTER_CRITICAL_ISR(&guard);
    tx_frames += BLOCK_FRAMES;
    tx_stamp = (uint32_t)esp_timer_get_time();
    portEXIT_CRITICAL_ISR(&guard);
    return false;
}
typedef struct {
    uint32_t due;
    Sound audio;
} Cue;
enum { CUE_COUNT = 24 };
static Cue cues[CUE_COUNT];
static unsigned head, tail;
static Sound live;
typedef struct {
    uint16_t color;
    uint8_t mode, level;
    bool active;
} Lamp;
static Lamp lamp;
static uint32_t pulse_time;
static int scheduled, late_max, pulses, dropped, errors, late_total, flashes;
static bool task_ok;
static void reset_clock(void) {
    portENTER_CRITICAL(&guard);
    head = tail = 0;
    tx_frames = expired_frames = written_frames = tx_stamp = 0;
    pulse_time = 0;
    live = (Sound){0};
    portEXIT_CRITICAL(&guard);
}
static void send_cue(Sound audio, int rate, int end) {
    portENTER_CRITICAL(&guard);
    int32_t ahead =
        (int32_t)(written_frames + expired_frames + DMA_BLOCKS * BLOCK_FRAMES + end - tx_frames);
    // The analysis window spans 16 ms. Timestamp its midpoint.
    uint32_t due = tx_stamp + (int32_t)((int64_t)ahead * 1000000 / rate) - 8000;
    if (!task_ok) {
        live = audio;
        portEXIT_CRITICAL(&guard);
        return;
    }
    unsigned next = (head + 1) % CUE_COUNT;
    if (next == tail) {
        tail = (tail + 1) % CUE_COUNT;
        dropped++;
    }
    cues[head] = (Cue){due, audio};
    head = next;
    scheduled++;
    portEXIT_CRITICAL(&guard);
}
Sound sound_read(void) {
    portENTER_CRITICAL(&guard);
    Sound a = live;
    portEXIT_CRITICAL(&guard);
    return a;
}
void light_update(const Studio *s) {
    Lamp next = {theme_color(s), s->led, s->brightness, s->playing && !s->paused && !s->seeking};
    portENTER_CRITICAL(&guard);
    lamp = next;
    portEXIT_CRITICAL(&guard);
}
static void sync_task(void *unused) {
    uint32_t last_rgb = 0xffffffff;
    for (;;) {
        uint32_t now = (uint32_t)esp_timer_get_time();
        bool attack = false;
        portENTER_CRITICAL(&guard);
        Lamp cfg = lamp;
        while (tail != head && (int32_t)(now - cues[tail].due) >= 0) {
            Cue *c = &cues[tail];
            if (c->audio.beats > live.beats && cfg.active) {
                pulse_time = c->due;
                attack = true;
                pulses++;
                int lag = (int32_t)(now - c->due);
                late_total += lag;
                if (lag > late_max)
                    late_max = lag;
            }
            live = c->audio;
            tail = (tail + 1) % CUE_COUNT;
        }
        if (!cfg.active)
            pulse_time = 0;
        uint32_t age = pulse_time ? (now - pulse_time) / 1000 : 999;
        if (age > 170)
            pulse_time = 0;
        Sound a = live;
        portEXIT_CRITICAL(&guard);
        if (led && encoder) {
            // A short flat attack makes the flash visible. Then fade to black
            // before the next onset instead of smearing hits together.
            int env = age < 19 ? 128 : age < 147 ? 147 - age : 0;
            int gain = cfg.mode == 1 ? 12 : cfg.mode == 2 ? 64 * env * env / 16384 : 0;
            int r = ((cfg.color >> 11) & 31) * gain / 31;
            int g = ((cfg.color >> 5) & 63) * gain / 63;
            int b = (cfg.color & 31) * gain / 31;
            if (cfg.mode == 3 && cfg.active) {
                r = a.band[1] / 3 + env / 8;
                g = a.band[7] / 3;
                b = a.band[13] / 3;
            }
            uint8_t grb[3] = {g * cfg.level / 4, r * cfg.level / 4, b * cfg.level / 4};
            uint32_t code = (grb[0] << 16) | (grb[1] << 8) | grb[2];
            if (last_rgb != code) {
                rmt_transmit_config_t opt = {0};
                bool ok = rmt_transmit(led, encoder, grb, 3, &opt) == ESP_OK &&
                          rmt_tx_wait_all_done(led, 10) == ESP_OK;
                if (ok)
                    last_rgb = code;
                portENTER_CRITICAL(&guard);
                if (!ok)
                    errors++;
                if (ok && attack && cfg.mode == 2 && code)
                    flashes++;
                portEXIT_CRITICAL(&guard);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}
void sync_stats(void) {
    portENTER_CRITICAL(&guard);
    int c = scheduled, p = pulses, f = flashes, d = dropped, e = errors, l = late_max, t = late_total;
    Lamp cfg = lamp;
    portEXIT_CRITICAL(&guard);
    printf("SIDE_A sync=%d led=%d active=%d cues=%d onsets=%d flashes=%d dropped=%d rmt_errors=%d "
           "mean_us=%d max_us=%d\n",
           task_ok, cfg.mode, cfg.active, c, p, f, d, e, p ? t / p : 0, l);
}
