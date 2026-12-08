// Raw MJPEG. Only one 84x84 baseline JPEG is decoded at a time.
// File and built-in sources share the same bounded frame parser.
#include "esp_timer.h"
extern const uint8_t sample_start[] asm("_binary_testclip_mjpg_start");
extern const uint8_t sample_end[] asm("_binary_testclip_mjpg_end");
static struct {
    FILE *file;
    size_t offset, size, used;
    int64_t due;
    int shown, loops, errors, deferred, attacks, fastest, slowest, last_beat, last_fx;
    unsigned char data[12288];
} motion;
static uint32_t scratch[1536];
typedef struct {
    const uint8_t *ptr;
    size_t remaining;
} FrameReader;
static UINT pull_frame(JDEC *d, BYTE *out, UINT n) {
    FrameReader *r = d->device;
    if (n > r->remaining)
        n = r->remaining;
    if (out && n)
        memcpy(out, r->ptr, n);
    r->ptr += n;
    r->remaining -= n;
    return n;
}
static bool decode_frame(const unsigned char *bytes, size_t size) {
    FrameReader f = {bytes, size};
    JDEC d = {0};
    if (jd_prepare(&d, pull_frame, scratch, sizeof scratch, &f) != JDR_OK || d.width != 84 ||
        d.height != 84)
        return false;
    return jd_decomp(&d, drawjpg, 0) == JDR_OK;
}
static void close_video(void) {
    if (motion.file)
        fclose(motion.file);
    ui.sample = ui.clip = false;
    ui.zoom = ui.glow = 0;
    motion.file = NULL;
    motion.used = motion.offset = motion.size = 0;
}
static bool video_frame(void) {
    size_t checked = 1;
    for (;;) {
        if (motion.used >= 2 && (motion.data[0] != 255 || motion.data[1] != 216))
            return false;
        for (; checked < motion.used; checked++) {
            if (motion.data[checked - 1] != 255 || motion.data[checked] != 217)
                continue;
            size_t n = checked + 1;
            if (!decode_frame(motion.data, n))
                return false;
            motion.used -= n;
            if (motion.used)
                memmove(motion.data, motion.data + n, motion.used);
            motion.shown++;
            return true;
        }
        if (motion.offset == motion.size) {
            if (motion.used || !motion.size)
                return false;
            if (motion.file && fseek(motion.file, 0, SEEK_SET))
                return false;
            motion.offset = 0;
            motion.loops++;
        }
        size_t n = sizeof motion.data - motion.used;
        if (n > 4096)
            n = 4096;
        if (n > motion.size - motion.offset)
            n = motion.size - motion.offset;
        if (!n)
            return false;
        if (ui.sample)
            memcpy(motion.data + motion.used, sample_start + motion.offset, n);
        else if (fread(motion.data + motion.used, 1, n, motion.file) != n)
            return false;
        motion.offset += n;
        motion.used += n;
    }
}
static bool start_video(const char *path) {
    close_video();
    {
        motion.file = fopen(path, "rb");
        if (!motion.file)
            return false;
        long size;
        if (fseek(motion.file, 0, SEEK_END) || (size = ftell(motion.file)) < 4 ||
            fseek(motion.file, 0, SEEK_SET)) {
            close_video();
            return false;
        }
        motion.size = size;
    }
    if (!video_frame()) {
        motion.errors++;
        close_video();
        return false;
    }
    ui.clip = true;
    motion.last_fx = -1;
    motion.due = esp_timer_get_time() + 100000;
    return true;
}
bool sample_cover(void) {
    close_video();
    motion.shown = motion.loops = motion.errors = motion.deferred = 0;
    motion.size = sample_end - sample_start;
    ui.sample = true;
    if (!video_frame()) {
        close_video();
        return false;
    }
    ui.clip = true;
    motion.last_fx = -1;
    motion.due = esp_timer_get_time() + 100000;
    return true;
}
static bool track_video(Track *t, bool shared) {
    char path[416];
    strlcpy(path, t->path, sizeof path);
    char *ext = strrchr(path, '.');
    if (!shared) {
        if (!ext)
            return false;
        strcpy(ext, ".mjpg");
        return start_video(path);
    }
    strcpy(strrchr(path, '/') + 1, "cover.mjpg");
    return start_video(path);
}
void video_tick(void) {
    if (!ui.clip)
        return;
    int64_t now = esp_timer_get_time();
    if (motion.last_fx != ui.fx) {
        motion.last_fx = ui.fx;
        motion.fastest = motion.slowest = motion.attacks = 0;
        motion.last_beat = ui.audio.beats;
        ui.glow = ui.zoom = 0;
    }
    if (!ui.playing || ui.paused || ui.seeking || ui.screen != LIVE) {
        ui.zoom = ui.glow = 0;
        motion.due = now + 100000;
        motion.last_beat = ui.audio.beats;
        return;
    }
    if (ui.audio.beats > motion.last_beat)
        motion.attacks++;
    motion.last_beat = ui.audio.beats;
    int delay = cover_effect(&ui);
    if (now < motion.due)
        return;
    if (!audio_ahead()) {
        motion.deferred++;
        motion.due = now + 30000;
        return;
    }
    if (!motion.fastest || motion.fastest > delay)
        motion.fastest = delay;
    if (delay > motion.slowest)
        motion.slowest = delay;
    motion.due += delay * 1000;
    if (motion.due <= now)
        motion.due = now + delay * 1000;
    if (!video_frame()) {
        motion.errors++;
        close_video();
        ui.cover = own_jpeg(&tracks[ui.current]) || still_cover(&tracks[ui.current]);
    }
}
void video_stats(void) {
    printf("SIDE_A video=%s frames=%d loops=%d errors=%d deferred=%d mode=%d fx=%d attacks=%d zoom=%d "
           "glow=%d delay_ms=%d..%d\n",
           ui.sample     ? "test"
           : motion.file ? "sd"
           : ui.cover    ? "still"
                         : "none",
           motion.shown, motion.loops, motion.errors, motion.deferred, ui.motion, ui.fx, motion.attacks,
           ui.zoom, ui.glow, motion.fastest, motion.slowest);
}
