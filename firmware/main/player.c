#include "music.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_random.h"
#include "esp_timer.h"
#include <stdlib.h>
#include <stdatomic.h>
#include <string.h>
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
typedef struct {
    int index, seek, epoch;
} Job;
static QueueHandle_t jobs;
static atomic_int epoch, ended, volume, position, duration, frames, outcome, stackmin;
static atomic_bool paused;
static int16_t samples[2304];
static unsigned char input[12288];
static mp3dec_t dec;
// One decoder owns the pool until the writer acknowledges completion.
// The bounded queue holds ten indices, with one extra block for each task.
enum { AHEAD = 10 };
typedef struct {
    int16_t data[2304];
    int n, ch, rate, sec;
} Packet;
static Packet pool[AHEAD + 2];
static QueueHandle_t ready;
static TaskHandle_t writer, decoder;
static atomic_bool failed;
static atomic_int maxread, stalls, rate_live, writer_stack, primed;
static int cursor, run_id;
static bool running;
static size_t read_audio(void *dst, size_t bytes, FILE *f) {
    int64_t start = esp_timer_get_time();
    size_t n = fread(dst, 1, bytes, f);
    int dt = (int)(esp_timer_get_time() - start);
    if (dt > maxread)
        maxread = dt;
    return n;
}
bool audio_ahead(void) {
    return ready && uxQueueMessagesWaiting(ready) >= 6;
}
void audio_stats(void) {
    printf("SIDE_A v1.6 hz=%d prefill_ms=%d ready=%u sd_max_us=%d waits=%d tx_overflows=%d written=%d "
           "writer_stack=%d sel=%d hits=%d query_len=%u screen=%d\n",
           rate_live, primed, ready ? (unsigned)uxQueueMessagesWaiting(ready) : 0, maxread, stalls,
           tx_drops(), frames, writer_stack, ui.sel, ui.hits, (unsigned)strlen(ui.query), ui.screen);
}
static void wake_writer(void) {
    if (!running) {
        running = true;
        xTaskNotifyGive(writer);
    }
}
static bool enqueue(int i) {
    while (run_id == epoch && !failed) {
        if (xQueueSend(ready, &i, pdMS_TO_TICKS(12)) == pdTRUE)
            return true;
    }
    return false;
}
static bool submit(int n, int ch, int hz, int sec) {
    if (n < 1 || ch < 1 || ch > 2 || n > 2304 / ch || hz < 8000 || hz > 48000)
        return false;
    Packet *b = &pool[cursor];
    b->n = n;
    b->ch = ch;
    b->rate = hz;
    b->sec = sec;
    memcpy(b->data, samples, 2 * n * ch);
    if (!enqueue(cursor))
        return false;
    cursor = (cursor + 1) % (AHEAD + 2);
    if (!running) {
        primed += 1000 * n / hz;
        if (primed >= 200 || uxQueueMessagesWaiting(ready) == AHEAD)
            wake_writer();
    }
    return true;
}
static void feed(void *unused) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        bool starved = false;
        while (run_id == epoch) {
            if (paused) {
                monitor_tx(false);
                vTaskDelay(5);
                continue;
            }
            int i;
            if (!xQueueReceive(ready, &i, pdMS_TO_TICKS(5))) {
                if (!starved) {
                    starved = true;
                    stalls++;
                }
                continue;
            }
            if (i < 0 || run_id != epoch)
                break;
            starved = false;
            Packet *b = &pool[i];
            rate_live = b->rate;
            if (!pcm(b->data, b->n, b->ch, b->rate, volume)) {
                failed = true;
                break;
            }
            if (run_id == epoch) {
                position = b->sec;
                frames++;
            }
        }
        monitor_tx(false);
        if (!failed && run_id == epoch && rate_live) {
            int tail = 10 * 256 * 1000 / rate_live + 3;
            for (int t = 0; t < tail && run_id == epoch; t += 4)
                vTaskDelay(4);
        }
        silence();
        writer_stack = uxTaskGetStackHighWaterMark(NULL);
        xTaskNotifyGive(decoder);
    }
}
static bool wait_play(int id) {
    return id == epoch && !failed;
}
// Sparse per-track index. Walk compressed frame headers until the target,
// decoding the last 12 frames to warm the MP3 bit reservoir and synthesis state.
static struct {
    Track *track;
    int count, hz, step, total;
    uint32_t at[1024];
} ix;
static uint32_t big32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
static int mp3(FILE *f, Track *t, Job j) {
    memset(&dec, 0, sizeof dec);
    mp3dec_init(&dec);
    if (ix.track != t) {
        memset(&ix, 0, sizeof ix);
        ix.track = t;
    }
    int valid = 0, offset = 0, frame = 0;
    bool started = false;
    int seek = j.seek;
    if (ix.total && seek >= ix.total)
        seek = ix.total - 1;
    uint32_t cursor = t->start;
    if (ix.count && seek) {
        int slot = ((int64_t)seek * ix.hz / ix.step - 12) / 128;
        if (slot >= ix.count)
            slot = ix.count - 1;
        if (slot < 0)
            slot = 0;
        frame = 128 * slot;
        cursor = ix.at[slot];
    }
    if (fseek(f, cursor, SEEK_SET))
        return -1;
    while (wait_play(j.epoch)) {
        if (valid < 4096 && !feof(f)) {
            if (valid && offset)
                memmove(input, input + offset, valid);
            offset = 0;
            int n = read_audio(input + valid, sizeof input - valid, f);
            if (!n && ferror(f))
                return -1;
            valid += n;
        }
        if (valid < 4)
            break;
        mp3dec_frame_info_t meta = {0};
        bool skip = ix.step && (int64_t)(frame + 12) * ix.step < (int64_t)seek * ix.hz;
        int n = mp3dec_decode_frame(&dec, input + offset, valid, skip ? NULL : samples, &meta);
        if (meta.frame_bytes < 1 || meta.frame_bytes > valid)
            break;
        const uint8_t *header = input + offset + meta.frame_offset;
        uint32_t at = cursor + meta.frame_offset;
        valid -= meta.frame_bytes;
        offset += meta.frame_bytes;
        cursor += meta.frame_bytes;
        if (meta.hz < 8000 || meta.frame_bytes - meta.frame_offset < 4)
            continue;
        if (!ix.step) {
            ix.hz = meta.hz;
            ix.step = hdr_frame_samples(header);
            int side = 4 + (HDR_TEST_MPEG1(header) ? (HDR_IS_MONO(header) ? 17 : 32)
                                                   : (HDR_IS_MONO(header) ? 9 : 17));
            if (meta.frame_bytes - meta.frame_offset >= side + 12) {
                const uint8_t *v = header + side;
                if ((!memcmp(v, "Xing", 4) || !memcmp(v, "Info", 4)) && (big32(v + 4) & 1)) {
                    int64_t len = (int64_t)big32(v + 8) * ix.step / ix.hz;
                    if (len > 0 && len < 86400)
                        ix.total = (int)len;
                }
            }
            if (ix.total && seek >= ix.total)
                seek = ix.total - 1;
        }
        if (!(frame % 128) && frame / 128 == ix.count && ix.count < 1024)
            ix.at[ix.count++] = at;
        frame++;
        int64_t end = (int64_t)frame * ix.step;
        if (ix.total)
            duration = ix.total;
        else if (frame == 1 || !(frame % 32) || !duration) {
            int estimate = (int)(((int64_t)(t->length - t->start) * end / ix.hz) / (cursor - t->start));
            duration = estimate > 0 ? estimate : 1;
        }
        if (skip || n <= 0 || end <= (int64_t)seek * ix.hz)
            continue;
        int64_t cut = (int64_t)seek * ix.hz - (end - n);
        if (cut > 0 && cut < n) {
            n -= (int)cut;
            memmove(samples, samples + cut * meta.channels, 2 * n * meta.channels);
        }
        if (!submit(n, meta.channels, meta.hz, end / ix.hz))
            return -2;
        started = true;
    }
    if (j.epoch == epoch && frame > 0) {
        int len = (int)((int64_t)frame * ix.step / ix.hz);
        if (len > 0)
            duration = ix.total = len;
        if (!started && seek > 0 && len <= seek) {
            j.seek = len > 1 ? len - 1 : 0;
            return mp3(f, t, j);
        }
    }
    return started ? 1 : -3;
}
static uint32_t little(const uint8_t *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | ((uint32_t)p[3] << 24);
}
static int wav(FILE *f, Track *t, Job j) {
    unsigned char h[20];
    int rate = 0, ch = 0;
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4))
        return -3;
    while (fread(h, 1, 8, f) == 8) {
        uint32_t n = little(h + 4);
        long start = ftell(f);
        if (start < 0 || n > t->length - start)
            return -3;
        if (!memcmp(h, "fmt ", 4)) {
            if (n < 16 || fread(h, 1, 16, f) != 16 || h[0] != 1 || h[1] || h[14] != 16 || h[15])
                return -3;
            rate = little(h + 4);
            ch = h[2];
            if ((ch != 1 && ch != 2) || rate < 8000 || rate > 48000)
                return -3;
        } else if (!memcmp(h, "data", 4) && rate) {
            int step = 2 * ch * rate;
            duration = n / step;
            int at = (j.seek < duration) ? j.seek * step : (duration > 0 ? (duration - 1) * step : 0);
            if (fseek(f, start + at, SEEK_SET))
                return -1;
            while (at < n && wait_play(j.epoch)) {
                int bytes = n - at > 4096 ? 4096 : n - at;
                if (read_audio(samples, bytes, f) != bytes)
                    return -1;
                at += bytes;
                if (!submit(bytes / (2 * ch), ch, rate, at / step))
                    return -2;
            }
            return 1;
        }
        if (fseek(f, start + n + (n & 1), SEEK_SET))
            return -1;
    }
    return -3;
}
static void task(void *unused) {
    Job j;
    for (;;) {
        if (!xQueueReceive(jobs, &j, portMAX_DELAY))
            continue;
        if (j.epoch != epoch)
            continue;
        xQueueReset(ready);
        cursor = 0;
        run_id = j.epoch;
        running = false;
        failed = false;
        maxread = stalls = rate_live = primed = 0;
        reset_tx_stats();
        Track *t = tracks + j.index;
        FILE *f = fopen(t->path, "rb");
        position = j.seek;
        duration = 0;
        frames = 0;
        int r = f ? (t->wav ? wav(f, t, j) : mp3(f, t, j)) : -1;
        if (f)
            fclose(f);
        wake_writer();
        enqueue(-1);
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (failed)
            r = -2;
        stackmin = uxTaskGetStackHighWaterMark(NULL);
        if (j.epoch == epoch) {
            outcome = r;
            ended = j.epoch;
        }
    }
}
void player_init(void) {
    jobs = xQueueCreate(1, sizeof(Job));
    ready = xQueueCreate(AHEAD, sizeof(int));
    if (!jobs || !ready ||
        xTaskCreatePinnedToCore(feed, "i2s_feed", 6144, NULL, 10, &writer, 1) != pdPASS ||
        xTaskCreatePinnedToCore(task, "sd_audio", 14336, NULL, 5, &decoder, 1) != pdPASS)
        jobs = NULL;
}
void halt(void) {
    epoch++;
    paused = false;
    ui.playing = ui.paused = false;
    ended = 0;
}
void start_track(int n, int skip) {
    if (!jobs || !ui.codec) {
        show("AUDIO INIT FAILED");
        return;
    }
    if (n < 0 || n >= ui.count) {
        show("ADD MP3 TO /MUSIC");
        return;
    }
    bool keep_sample = ui.sample && n == ui.current;
    halt();
    ui.current = n;
    ui.seconds = skip;
    ui.total = 0;
    ui.elapsed = 0;
    ui.pose_ms = 0;
    ui.beat_phase = ui.beat_age = ui.beat_count = ui.phrase = 0;
    ui.period_ms = 500;
    ui.screen = LIVE;
    ui.cover = keep_sample || load_cover(tracks + n);
    ui.playing = true;
    ui.notice[0] = 0;
    Job j = {n, skip, epoch};
    volume = ui.volume;
    position = skip;
    duration = 0;
    frames = 0;
    xQueueOverwrite(jobs, &j);
}
void scrub_audio(bool hold) {
    paused = hold || ui.paused;
}
void seek_to(int sec) {
    if (!ui.count)
        return;
    if (sec < 0)
        sec = 0;
    if (ui.total > 0 && sec >= ui.total)
        sec = ui.total - 1;
    if (ui.playing) {
        epoch++;
        ended = 0;
        paused = ui.paused;
        Job j = {ui.current, sec, epoch};
        position = sec;
        frames = 0;
        xQueueOverwrite(jobs, &j);
    }
    ui.seconds = sec;
    if (!ui.playing || ui.paused)
        persist();
}
void step(int delta) {
    if (!ui.count)
        return;
    int n = (ui.current + ui.count + delta) % ui.count;
    if (delta > 0 && ui.queued >= 0) {
        n = ui.queued;
        ui.queued = -1;
    } else if (ui.shuffle && ui.count > 1)
        n = (ui.current + 1 + esp_random() % (ui.count - 1)) % ui.count;
    start_track(n, 0);
}
void toggle(void) {
    if (!ui.playing) {
        start_track(ui.current, ui.seconds);
        return;
    }
    ui.paused = !ui.paused;
    paused = ui.paused;
    if (paused)
        persist();
}
extern bool single_test(void);
void tick(void) {
    volume = ui.volume;
    if (!ui.playing)
        return;
    ui.seconds = position;
    ui.total = duration;
    ui.frames = frames;
    if (ended != epoch)
        return;
    int result = outcome;
    ended = 0;
    ui.playing = ui.paused = false;
    ui.seconds = 0;
    if (result < 0) {
        show(result == -1 ? "SD READ ERROR" : result == -2 ? "I2S FAILED" : "UNSUPPORTED AUDIO");
        return;
    }
    if (single_test()) {
        persist();
        show("END / SPACE REPLAY");
        return;
    }
    if (ui.repeat == 1)
        start_track(ui.current, 0);
    else if (ui.queued >= 0 || ui.shuffle || ui.repeat == 2 || ui.current + 1 < ui.count)
        step(1);
    else
        show("SIDE A / END");
}
int audio_stack(void) {
    return stackmin;
}
