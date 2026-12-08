#include "music.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include "esp32s3/rom/tjpgd.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
Track tracks[LIMIT];
static uint32_t be(const unsigned char *b, int bits) {
    uint32_t n = 0;
    for (int i = 0; i < 4; i++)
        n = (n << bits) | (b[i] & ((1 << bits) - 1));
    return n;
}
static void metadata(FILE *f, Track *t, char *name, char *artist, char *album) {
    unsigned char h[10], b[512];
    if (fread(h, 1, 10, f) != 10 || memcmp(h, "ID3", 3))
        return;
    uint32_t end = 10 + be(h + 6, 7);
    if (end > t->length)
        return;
    t->start = end;
    if (h[3] != 3 && h[3] != 4)
        return;
    int bits = h[3] == 4 ? 7 : 8;
    for (int i = 0; i < 96; i++) {
        if (fread(h, 1, 10, f) != 10 || !h[0])
            break;
        uint32_t n = be(h + 4, bits), pos = ftell(f);
        if (!n || pos > end || n > end - pos)
            break;
        char *out = !memcmp(h, "TIT2", 4)   ? name
                    : !memcmp(h, "TPE1", 4) ? artist
                    : !memcmp(h, "TALB", 4) ? album
                                            : NULL;
        if (out || !memcmp(h, "APIC", 4)) {
            int k = fread(b, 1, n > sizeof b ? sizeof b : n, f);
            if (out && k > 1) {
                int step = (b[0] == 1 || b[0] == 2) ? 2 : 1, le = (b[0] == 1 && b[1] == 255),
                    at = step == 2 && k >= 3 && (b[1] == 255 || b[1] == 254) ? 3 : 1;
                int w = 0;
                for (; at + step <= k && w < 86; at += step) {
                    int ch = step == 1 ? b[at] : le ? b[at] + 256 * b[at + 1] : 256 * b[at] + b[at + 1];
                    if (!ch)
                        break;
                    if (ch >= 32 && ch < 127)
                        out[w++] = ch;
                    else if (step == 2 || (ch & 192) != 128)
                        out[w++] = '?';
                }
                if (w)
                    out[w] = 0;
            } else if (!out && !t->art) {
                for (int m = 1; m + 2 < k; m++)
                    if (b[m] == 255 && b[m + 1] == 216 && b[m + 2] == 255) {
                        t->art = pos + m;
                        break;
                    }
            }
        }
        if (fseek(f, pos + n, SEEK_SET))
            break;
    }
}
static void add(const char *path) {
    if (ui.count >= LIMIT || esp_get_free_heap_size() < 56000)
        return;
    const char *dot = strrchr(path, '.');
    if (!dot || (strcasecmp(dot, ".mp3") && strcasecmp(dot, ".wav")))
        return;
    FILE *f = fopen(path, "rb");
    if (!f)
        return;
    Track t = {.wav = !strcasecmp(dot, ".wav"), .hash = 2166136261u};
    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    rewind(f);
    if (length < 44) {
        fclose(f);
        return;
    }
    t.length = length;
    char name[96] = {0}, artist[96] = "", album[96] = "";
    const char *file = strrchr(path, '/') + 1;
    snprintf(name, sizeof name, "%.*s", (int)(dot - file), file);
    if (!t.wav)
        metadata(f, &t, name, artist, album);
    fclose(f);
    for (const unsigned char *c = (const unsigned char *)path; *c; c++)
        t.hash = (t.hash ^ *c) * 16777619u;
    t.path = strdup(path);
    t.title = strdup(name);
    t.artist = strdup(artist);
    t.album = strdup(album);
    if (t.path && t.title && t.artist && t.album)
        tracks[ui.count++] = t;
    else {
        free(t.path);
        free(t.title);
        free(t.artist);
        free(t.album);
    }
}
static void walk(const char *path, int depth) {
    DIR *dir = opendir(path);
    if (!dir)
        return;
    struct dirent *e;
    char next[384];
    unsigned j = 0;
    while ((e = readdir(dir)) && ui.count < LIMIT) {
        if (e->d_name[0] == '.')
            continue;
        if (snprintf(next, sizeof next, "%s/%s", path, e->d_name) >= (int)sizeof next)
            continue;
        if (e->d_type == DT_DIR) {
            if (depth < 4 &&
                (depth || !strcasecmp(e->d_name, "Music") || !strcasecmp(e->d_name, "Songs")))
                walk(next, depth + 1);
        } else
            add(next);
        if (++j % 10 == 0)
            vTaskDelay(1);
    }
    closedir(dir);
}
static int cmp(const void *a, const void *b) {
    return strcasecmp(((const Track *)a)->path, ((const Track *)b)->path);
}
void scan(void) {
    if (!ui.sd)
        return;
    walk("/sd", 0);
    qsort(tracks, ui.count, sizeof(Track), cmp);
}
static bool has(const char *s, const char *q) {
    size_t n = strlen(q);
    if (!n)
        return true;
    while (*s) {
        if (!strncasecmp(s++, q, n))
            return true;
    }
    return false;
}
void filter(void) {
    ui.sel = 0;
    ui.hits = 0;
    for (int i = 0; i < ui.count; i++) {
        Track *t = tracks + i;
        if (ui.mode && !t->favorite)
            continue;
        if (has(t->title, ui.query) || has(t->artist, ui.query) || has(t->album, ui.query) ||
            has(t->path, ui.query))
            ui.index[ui.hits++] = i;
    }
}
static UINT readjpg(JDEC *d, BYTE *buf, UINT n) {
    FILE *f = d->device;
    return buf ? fread(buf, 1, n, f) : (!fseek(f, n, SEEK_CUR) ? n : 0);
}
static UINT drawjpg(JDEC *d, void *data, JRECT *r) {
    unsigned w = d->width >> d->scale, h = d->height >> d->scale;
    if (!w || !h)
        return 0;
    int stride = r->right - r->left + 1;
    for (int j = (r->top * 84 + h - 1) / h; j < 84 && j * h / 84 <= r->bottom; j++) {
        for (int i = (r->left * 84 + w - 1) / w; i < 84 && i * w / 84 <= r->right; i++) {
            uint8_t *p = (uint8_t *)data + 3 * ((j * h / 84 - r->top) * stride + i * w / 84 - r->left);
            ui.art[j * 84 + i] = ((p[0] & 248) << 8) | ((p[1] & 252) << 3) | (p[2] >> 3);
        }
    }
    return 1;
}
static bool jpeg(const char *name, long offset) {
    FILE *f = fopen(name, "rb");
    if (!f)
        return false;
    fseek(f, offset, SEEK_SET);
    JDEC d = {0};
    void *work = malloc(6144);
    bool ok = false;
    if (work && jd_prepare(&d, readjpg, work, 6144, f) == JDR_OK && d.width && d.height &&
        d.width <= 4096 && d.height <= 4096) {
        int scale = 0;
        while (scale < 3 && (d.width >> (scale + 1)) >= 84 && (d.height >> (scale + 1)) >= 84)
            scale++;
        ok = jd_decomp(&d, drawjpg, scale) == JDR_OK;
    }
    free(work);
    fclose(f);
    return ok;
}
static bool own_jpeg(Track *t) {
    char own[416];
    strlcpy(own, t->path, sizeof own);
    char *ext = strrchr(own, '.');
    if (ext) {
        strcpy(ext, ".jpg");
        if (jpeg(own, 0))
            return true;
    }
    return false;
}
static bool still_cover(Track *t) {
    bool ok = t->art && jpeg(t->path, t->art);
    if (!ok) {
        char path[416];
        strlcpy(path, t->path, sizeof path);
        char *tail = strrchr(path, '/') + 1;
        strcpy(tail, "cover.jpg");
        ok = jpeg(path, 0);
        if (!ok) {
            strcpy(tail, "folder.jpg");
            ok = jpeg(path, 0);
        }
    }
    return ok;
}
#include "motion.inc"
bool load_cover(Track *t) {
    close_video();
    motion.shown = motion.loops = motion.errors = motion.deferred = 0;
    bool ok = false;
    if (ui.motion == 0)
        ok = track_video(t, false) || own_jpeg(t) || track_video(t, true);
    if (ui.motion == 1)
        ok = own_jpeg(t);
    if (!ok && ui.motion != 2)
        ok = still_cover(t);
    int best = 0;
    ui.accent = 0;
    if (ok)
        for (int i = 0; i < 7056; i += 7) {
            uint16_t c = ui.art[i];
            int a = (c >> 11) * 8, b = ((c >> 5) & 63) * 4, d = (c & 31) * 8;
            int v = abs(a - b) + abs(b - d) + abs(d - a) + a + b + d;
            if (v > best) {
                best = v;
                ui.accent = c;
            }
        }
    return ok;
}
extern const unsigned char song_start[] asm("_binary_neon_mp3_start");
extern const unsigned char song_end[] asm("_binary_neon_mp3_end");
int install_demo(void) {
    if (!ui.sd || ui.count >= LIMIT)
        return -1;
    const char *path = "/sd/NEONRUN.MP3";
    for (int i = 0; i < ui.count; i++)
        if (!strcasecmp(tracks[i].path, path))
            return i;
    struct stat st;
    if (!stat(path, &st))
        return -1;
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;
    size_t n = song_end - song_start, done = fwrite(song_start, 1, n, f);
    int err = fclose(f);
    if (n != done || err)
        return -1;
    int old = ui.count;
    add(path);
    return ui.count > old ? old : -1;
}
