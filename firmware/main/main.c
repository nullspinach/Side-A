#include "music.h"
#include "ns_keymap.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_timer.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_system.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
Studio ui = {.volume = 14, .led = 2, .screen = START, .queued = -1, .brightness = 2};
static nvs_handle_t prefs;
static int64_t boot, expire;
static uint16_t stripe[6480] __attribute__((aligned(4)));
static uint32_t favorites[LIMIT];
static unsigned nf;
static int idle, peak, beats, blocks, active_frames;
int audio_stack(void);
static bool one_song;
static int audition = -1;
void show(const char *s) {
    strlcpy(ui.notice, s, sizeof ui.notice);
    expire = esp_timer_get_time() + 1850000;
}
void persist(void) {
    if (!prefs || audition >= 0)
        return;
    nvs_set_u8(prefs, "artrev", 1);
    nvs_set_u8(prefs, "palette", ui.theme);
    nvs_set_u8(prefs, "effect", ui.fx);
    nvs_set_u32(prefs, "opts",
                (ui.theme < 5           ? ui.theme
                 : ui.theme == FROM_ART ? 5
                                        : 0) |
                    (ui.led << 4) | (ui.brightness << 8) | (ui.scene << 12) | (ui.repeat << 16) |
                    (ui.shuffle << 20) | (ui.motion << 21));
    if (ui.count) {
        nvs_set_u32(prefs, "song", tracks[ui.current].hash);
        nvs_set_u32(prefs, "sec", ui.seconds);
    }
    nvs_commit(prefs);
}
static void restore(void) {
    uint32_t o, h = 0, sec = 0;
    if (nvs_get_u32(prefs, "opts", &o) == ESP_OK) {
        ui.theme = (o & 15) % 6;
        ui.led = o >> 4 & 3;
        ui.brightness = o >> 8 & 7;
        if (ui.brightness < 1 || ui.brightness > 4)
            ui.brightness = 2;
        ui.scene = o >> 12 & 1;
        ui.repeat = (o >> 16 & 3) % 3;
        ui.shuffle = o >> 20 & 1;
        ui.motion = (o >> 21 & 3) % 3;
        uint8_t rev = 0;
        if (ui.motion == 2 && nvs_get_u8(prefs, "artrev", &rev) != ESP_OK)
            ui.motion = 0;
    }
    uint8_t pal, fx;
    if (ui.theme == 5)
        ui.theme = FROM_ART;
    if (nvs_get_u8(prefs, "palette", &pal) == ESP_OK && pal <= FROM_ART)
        ui.theme = pal;
    if (nvs_get_u8(prefs, "effect", &fx) == ESP_OK && fx < 4)
        ui.fx = fx;
    nvs_get_u32(prefs, "song", &h);
    nvs_get_u32(prefs, "sec", &sec);
    size_t sz = sizeof favorites;
    if (nvs_get_blob(prefs, "likes", favorites, &sz) == ESP_OK)
        nf = sz / 4;
    for (int i = 0; i < ui.count; i++) {
        if (tracks[i].hash == h) {
            ui.current = i;
            ui.seconds = sec < 86400 ? sec : 0;
        }
        for (unsigned j = 0; j < nf; j++)
            if (favorites[j] == tracks[i].hash)
                tracks[i].favorite = true;
    }
    if (ui.count)
        ui.cover = load_cover(tracks + ui.current);
}
static void like(int n) {
    if (n < 0 || n >= ui.count)
        return;
    Track *t = tracks + n;
    t->favorite = !t->favorite;
    if (t->favorite && nf < LIMIT)
        favorites[nf++] = t->hash;
    else
        for (unsigned i = 0; i < nf; i++)
            if (favorites[i] == t->hash) {
                favorites[i] = favorites[--nf];
                break;
            }
    nvs_set_blob(prefs, "likes", favorites, nf * 4);
    nvs_commit(prefs);
    show(t->favorite ? "FAVORITE +" : "FAVORITE REMOVED");
}
static void pose(int n) {
    if (ui.pose != n) {
        ui.pose = n;
        ui.pose_ms = 0;
    }
}
// A 4-beat phrase drives the feet and face together. Onsets correct the
// phase gradually so a snare on an offbeat cannot teleport a planted foot.
static void animate(int dt) {
    ui.pose_ms = (ui.pose_ms + dt) % 3600000;
    if (ui.screen == START) {
        pose(ui.ms < 850 ? BUDDY_SLEEPING : ui.ms < 1320 ? BUDDY_SURPRISED : BUDDY_GREETING);
        return;
    }
    bool gallery = ui.screen == FACES;
    if (!ui.playing || ui.paused) {
        ui.kick_ms = 1000;
        ui.beat_count = ui.audio.beats;
        ui.beat_age = 0;
        ui.jump = 0;
        if (gallery)
            return;
        idle += dt;
        if (idle < 1100)
            pose(ui.paused ? BUDDY_CONFUSED : BUDDY_WINK);
        else if (idle < 5300)
            pose(ui.paused ? BUDDY_TIRED : BUDDY_CURIOUS);
        else if (idle < 9000)
            pose(95);
        else if (ui.paused)
            pose(BUDDY_SLEEPING);
        else if (ui.pose_ms > 2700)
            pose((int[]){3, 9, 15, 16, 18, 19, 28, 31, 60, 61, 62, 63, 64, 65, 66, 67, 69,
                         87}[esp_random() % 18]);
        return;
    }
    idle = 0;
    if (ui.period_ms < 250)
        ui.period_ms = 500;
    if (ui.kick_ms < 2000)
        ui.kick_ms += dt;
    if (ui.beat_age < 5000)
        ui.beat_age += dt;
    bool onset = ui.audio.beats > ui.beat_count && ui.beat_age >= 190;
    if (ui.audio.beats < ui.beat_count)
        ui.beat_age = 0;
    ui.beat_count = ui.audio.beats;
    int advance = dt * 1000 / ui.period_ms;
    if (onset) {
        int interval = ui.beat_age;
        if (interval < 300)
            interval *= 2;
        if (interval > 820 && interval <= 1560)
            interval /= 2;
        if (interval >= 300 && interval <= 820)
            ui.period_ms = (ui.period_ms * 3 + interval) / 4;
        int error = 500 - (ui.beat_phase + advance + 500) % 1000;
        if (abs(error) < 340)
            advance += error / 4;
        if (advance < 1)
            advance = 1;
        ui.kick_ms = ui.beat_age = 0;
        ui.side ^= 1;
    }
    if (ui.beat_age > 1300 && ui.audio.level < 3)
        advance = 0;
    if (ui.seeking || !ui.audio.blocks)
        advance = 0;
    ui.jump = ui.audio.hit / 17;
    ui.elapsed = (ui.elapsed + dt) % 3600000;
    int old = ui.beat_phase;
    ui.beat_phase = (old + advance) % 4000;
    if (ui.beat_phase < old)
        ui.phrase++;
    if (gallery)
        return;
    if (ui.locked) {
        pose(ui.locked - 1);
        return;
    }
    if (ui.phrase == 0) {
        pose(100);
        return;
    }
    if (ui.beat_phase < old || ui.pose_ms > 6000) {
        // A coprime stride visits every routine. Bass, treble and attack pick
        // the expression. Every fifth phrase brings back an original clip.
        unsigned n = (unsigned)ui.phrase;
        int step = (int)((n - n / 5) * 7 % 25);
        int mood = (ui.audio.bass / 7 + ui.audio.band[12] / 8 + ui.audio.level / 9 + ui.side + n) % 12;
        int id = n % 5 ? 100 + 12 * step + mood : (int)((n / 5 * 37) % 100);
        pose(id);
    }
}
static bool arrow(int k) {
    return k >= NS_KEY_UP && k <= NS_KEY_RIGHT;
}
static void navigate(int k) {
    int n = ui.hits;
    if (!n)
        return;
    int sign = (k == NS_KEY_UP || k == NS_KEY_LEFT) ? -1 : 1;
    if (k == NS_KEY_UP || k == NS_KEY_DOWN || n <= 4)
        ui.sel = (ui.sel + n + sign) % n;
    else {
        int pages = (n + 3) / 4;
        int page = (ui.sel / 4 + pages + sign) % pages;
        ui.sel = page * 4 + ui.sel % 4;
        if (ui.sel >= n)
            ui.sel = n - 1;
    }
    ui.notice[0] = 0;
}
static void handle(int k) {
    if (ui.screen == COLORS) {
        if (k == NS_KEY_ESC) {
            ui.screen = ui.return_screen;
            return;
        }
        if (k == NS_KEY_ENTER) {
            ui.theme = ui.choice;
            ui.screen = ui.return_screen;
            persist();
            show(theme_name(ui.theme));
            return;
        }
        if (k == 'a') {
            ui.choice = FROM_ART;
            return;
        }
        if (arrow(k) || k == 'c') {
            int d = k == NS_KEY_UP ? -10 : k == NS_KEY_DOWN ? 10 : k == NS_KEY_LEFT ? -1 : 1;
            ui.choice = (ui.choice + COLOR_COUNT + d) % COLOR_COUNT;
        }
        return;
    }
    if (k == NS_KEY_ESC) {
        if (ui.screen == FACES)
            pose(ui.locked ? ui.locked - 1 : 100);
        ui.screen = LIVE;
        ui.notice[0] = 0;
        ui.pose_ms = 2300;
        return;
    }
    if (ui.screen == HELP) {
        if (arrow(k)) {
            ui.menu = (ui.menu + ((k == NS_KEY_UP || k == NS_KEY_LEFT) ? 5 : 1)) % 6;
            return;
        }
        if (k == NS_KEY_ENTER) {
            k = "rsge d"[ui.menu];
            ui.screen = LIVE;
            if (k == ' ')
                return;
        }
    }
    if ((ui.screen == SEARCH || ui.screen == RESULTS) && arrow(k)) {
        navigate(k);
        return;
    }
    if (ui.screen == SEARCH) {
        int len = strlen(ui.query);
        if (k == NS_KEY_ENTER) {
            if (ui.hits) {
                one_song = false;
                start_track(ui.index[ui.sel], 0);
            }
            return;
        }
        if (k == NS_KEY_TAB) {
            ui.screen = RESULTS;
            return;
        }
        if (k == NS_KEY_BS && len)
            ui.query[len - 1] = 0;
        else if (k == 127)
            ui.query[0] = 0;
        else if (k >= 32 && k <= 126 && len < 47) {
            ui.query[len] = k;
            ui.query[len + 1] = 0;
        } else
            return;
        filter();
        return;
    }
    if (ui.screen == FACES) {
        if (arrow(k)) {
            int delta = k == NS_KEY_RIGHT ? 1 : k == NS_KEY_LEFT ? -1 : k == NS_KEY_UP ? -12 : 12;
            pose((ui.pose + BUDDY_POSE_COUNT + delta) % BUDDY_POSE_COUNT);
        } else if (k == NS_KEY_ENTER || k == ' ') {
            ui.locked = ui.pose + 1;
            ui.screen = LIVE;
            show("DANCE LOCKED / Z AUTO");
        } else if (k == 'z') {
            ui.locked = 0;
            ui.screen = LIVE;
            show("DANCE / AUTO");
        } else if (k == 'e')
            handle(NS_KEY_ESC);
        return;
    }
    if (k == 's' || k == 'r' || k == 'g') {
        ui.screen = k == 's' ? SEARCH : RESULTS;
        ui.mode = k == 'g';
        ui.query[0] = 0;
        ui.notice[0] = 0;
        filter();
        return;
    }
    if (ui.screen == RESULTS) {
        if (k == NS_KEY_TAB && !ui.mode) {
            ui.screen = SEARCH;
            return;
        }
        if (ui.hits) {

            int n = ui.index[ui.sel];
            if (k == NS_KEY_ENTER || k == ' ') {
                one_song = false;
                start_track(n, 0);
            }
            if (k == 'q') {
                ui.queued = n;
                show("QUEUED NEXT");
            }
            if (k == 'f') {
                like(n);
                if (ui.mode)
                    filter();
            }
        }
        return;
    }
    switch (k) {
    case 'h':
        ui.menu = 0;
        ui.screen = ui.screen == HELP ? LIVE : HELP;
        break;
    case 'e':
        ui.screen = FACES;
        pose(ui.locked ? ui.locked - 1 : 100);
        ui.pose_ms = 0;
        break;
    case 'z':
        ui.locked = 0;
        show("DANCE / AUTO");
        break;
    case 'b':
        boot = esp_timer_get_time();
        ui.ms = 0;
        ui.screen = START;
        break;
    case 'd':
        ui.screen = ui.screen == FULL ? LIVE : FULL;
        break;
    case 'm':
        ui.motion = (ui.motion + 1) % 3;
        if (ui.count)
            ui.cover = load_cover(&tracks[ui.current]);
        show((const char *[]){"COVER / AUTO", "COVER / STILL", "COVER / OFF"}[ui.motion]);
        persist();
        break;
    case 'v':
        ui.scene ^= 1;
        show(ui.scene ? "STAGE / DANCE" : "STAGE / FREE ROAM");
        persist();
        break;
    case 'c':
        ui.choice = ui.theme;
        ui.return_screen = ui.screen == FULL ? FULL : LIVE;
        ui.screen = COLORS;
        break;
    case 'p':
        ui.fx = (ui.fx + 1) % 4;
        persist();
        show(
            (const char *[]){"CLIP / PLAIN", "CLIP / ZOOM + RIM", "CLIP / RIM", "CLIP / TEMPO"}[ui.fx]);
        break;
    case 'y':
        if (!ui.count)
            break;
        if (ui.sample) {
            ui.cover = load_cover(tracks + ui.current);
            show("TRACK COVER");
        } else if (sample_cover()) {
            ui.cover = true;
            ui.screen = LIVE;
            show("TEST CLIP / P EFFECT");
        } else {
            ui.cover = load_cover(tracks + ui.current);
            show("TEST CLIP ERROR");
        }
        break;
    case 'k':
        ui.brightness = ui.brightness % 4 + 1;
        show((const char *[]){"", "LED 25%", "LED 50%", "LED 75%", "LED 100%"}[ui.brightness]);
        persist();
        break;
    case 'l':
        ui.led = (ui.led + 1) % 4;
        show((const char *[]){"LED OFF", "LED STEADY", "LED BEAT", "LED SPECTRUM"}[ui.led]);
        persist();
        break;
    case 'f':
        like(ui.current);
        break;
    case 'a':
        ui.shuffle = !ui.shuffle;
        show(ui.shuffle ? "SHUFFLE ON" : "SHUFFLE OFF");
        persist();
        break;
    case 't':
        ui.repeat = (ui.repeat + 1) % 3;
        show((const char *[]){"REPEAT OFF", "REPEAT SONG", "REPEAT ALL"}[ui.repeat]);
        persist();
        break;
    case 'x':
        halt();
        ui.seconds = 0;
        show("STOPPED");
        persist();
        break;
    case ' ':
    case NS_KEY_ENTER:
        toggle();
        break;
    case NS_KEY_RIGHT:
    case NS_KEY_LEFT:
        one_song = false;
        step(k == NS_KEY_RIGHT ? 1 : -1);
        break;
    case NS_KEY_UP:
    case NS_KEY_DOWN: {
        int v = ui.volume + (k == NS_KEY_UP ? 3 : -3);
        ui.volume = v < 0 ? 0 : v > 100 ? 100 : v;
        char b[26];
        snprintf(b, sizeof b, "VOLUME %d", ui.volume);
        show(b);
        break;
    }
    }
}
// Only the transport screens defer horizontal arrows until release.
static int held, origin, held_track;
static int64_t pressed_at;
static void cancel_hold(void) {
    if (ui.seeking)
        scrub_audio(false);
    held = ui.seeking = 0;
}
static void update_hold(int64_t now) {
    if (!held)
        return;
    if ((ui.screen != LIVE && ui.screen != FULL) || held_track != ui.current ||
        now - pressed_at > 30000000) {
        cancel_hold();
        return;
    }
    int ms = (int)((now - pressed_at) / 1000);
    if (ms < 420)
        return;
    if (!ui.seeking) {
        origin = ui.seconds;
        ui.seeking = held == NS_KEY_RIGHT ? 1 : -1;
        scrub_audio(true);
        ui.notice[0] = 0;
    }
    int steps = (ms - 420) / 280;
    int delta = 5 + steps * 5 + (steps > 8 ? (steps - 8) * 5 : 0);
    ui.target = origin + ui.seeking * delta;
    if (ui.total > 0 && ui.target >= ui.total)
        ui.target = ui.total - 1;
    if (ui.target < 0)
        ui.target = 0;
}
static void key_event(int key, int64_t now) {
    if (key < 0) {
        if (held != -key)
            return;
        update_hold(now);
        if (!held)
            return;
        int k = held;
        held = 0;
        if (ui.seeking) {
            ui.seeking = 0;
            seek_to(ui.target);
            scrub_audio(false);
        } else
            handle(k);
        return;
    }
    if (key >= NS_KEY_FN && key <= NS_KEY_ALT)
        return;
    if ((key == NS_KEY_LEFT || key == NS_KEY_RIGHT) && (ui.screen == LIVE || ui.screen == FULL) &&
        ui.count) {
        if (held == key)
            return;
        cancel_hold();
        held = key;
        pressed_at = now;
        held_track = ui.current;
        return;
    }
    cancel_hold();
    handle(key);
}
static void console(void) {
    static char line[80];
    static unsigned used;
    char ch;
    while (usb_serial_jtag_read_bytes(&ch, 1, 0) == 1) {
        if (ch == '\r')
            continue;
        if (ch != '\n') {
            if (used < sizeof line - 1)
                line[used++] = ch;
            continue;
        }
        line[used] = 0;
        used = 0;
        if (!strcmp(line, "stats"))
            audio_stats();
        else if (!strcmp(line, "sync"))
            sync_stats();
        else if (!strcmp(line, "colors"))
            printf("SIDE_A themes=%d saved=%d preview=%d name=%s screen=%d rgb=%04x fx=%d led=%d\n",
                   COLOR_COUNT, ui.theme, ui.choice,
                   theme_name(ui.screen == COLORS ? ui.choice : ui.theme), ui.screen, theme_color(&ui),
                   ui.fx, ui.led);
        else if (!strcmp(line, "sample") && ui.screen == LIVE)
            handle('y');
        else if (!strcmp(line, "fx") && ui.screen == LIVE)
            handle('p');
        else if (!strcmp(line, "palette") && ui.screen == LIVE)
            handle('c');
        else if (!strcmp(line, "apply") && ui.screen == COLORS)
            handle(NS_KEY_ENTER);
        else if (!strcmp(line, "video"))
            video_stats();
        else if (!strcmp(line, "pin") && ui.screen == FACES)
            handle(NS_KEY_ENTER);
        else if (!strcmp(line, "auto") && (ui.screen == LIVE || ui.screen == FACES))
            handle('z');
        else if (!strcmp(line, "dance"))
            printf("SIDE_A id=%d name=%s period=%d phase=%d phrase=%d lock=%d cover=%d\n", ui.pose + 1,
                   buddy_pose_name(ui.pose), ui.period_ms, ui.beat_phase, ui.phrase, ui.locked,
                   ui.cover);
        else if (audition >= 0 && (!strcmp(line, "right+") || !strcmp(line, "right-") ||
                                   !strcmp(line, "left+") || !strcmp(line, "left-"))) {
            int arrow = line[0] == 'r' ? NS_KEY_RIGHT : NS_KEY_LEFT;
            key_event(line[strlen(line) - 1] == '+' ? arrow : -arrow, esp_timer_get_time());
            printf("SIDE_A key=%s dir=%d target=%d pos=%d paused=%d track=%d\n", line, ui.seeking,
                   ui.target, ui.seconds, ui.paused, ui.current);
        } else if (!strcmp(line, "intro") && ui.screen == LIVE)
            handle('b');
        else if (!strcmp(line, "audition") && !ui.playing && ui.count && audition < 0) {
            audition = ui.seconds;
            one_song = true;
            start_track(ui.current, ui.seconds);
        } else if (!strcmp(line, "finish") && audition >= 0) {
            cancel_hold();
            halt();
            ui.seconds = audition;
            audition = -1;
            ui.screen = LIVE;
            one_song = false;
        } else if (!strncmp(line, "nav ", 4)) {
            // Replay physical arrow events through the production matrix decoder.
            ns_key_state_t state = {0};
            ns_keyev_t e;
            for (char *c = line + 4; *c; c++) {
                const char *names = "UDLR";
                const char *d = strchr(names, *c);
                if (d) {
                    if (ui.screen != SEARCH && ui.screen != RESULTS && ui.screen != HELP &&
                        ui.screen != FACES && ui.screen != COLORS)
                        continue;
                    uint8_t raw = (uint8_t[]){0xb9, 0xba, 0xb6, 0xc0}[d - names];
                    if (ns_key_decode(&state, raw, &e) && e.pressed)
                        handle(e.ch);
                    ns_key_decode(&state, raw & 127, &e);
                } else if (*c == '!')
                    handle(NS_KEY_ESC);
                else if (*c == '_')
                    handle(NS_KEY_TAB);
                else if (*c == '^')
                    ns_key_decode(&state, 0x83, &e);
                else if (*c == '~')
                    ns_key_decode(&state, 0x03, &e);
                else if (strchr("srghe", *c))
                    handle(*c);
            }
            printf("SIDE_A nav screen=%d sel=%d hits=%d len=%u menu=%d face=%d\n", ui.screen, ui.sel,
                   ui.hits, (unsigned)strlen(ui.query), ui.menu, ui.pose);
        } else if (!strcmp(line, "status")) {
            printf("SIDE_A slot=%s keys=%d sd=%d codec=%d rgb=%d led=%d songs=%d n=%d playing=%d "
                   "pause=%d vol=%d sec=%d total=%d cover=%d poses=%u pose=%d screen=%d frames=%d "
                   "blocks=%d beats=%d peak=%d heap=%u min=%u stack=%u audio_stack=%d info=%s\n",
                   esp_ota_get_running_partition()->label, ui.keyboard, ui.sd, ui.codec, ui.light,
                   ui.led, ui.count, ui.current, ui.playing, ui.paused, ui.volume, ui.seconds, ui.total,
                   ui.cover, buddy_pose_count(), ui.pose, ui.screen, active_frames, blocks, beats, peak,
                   (unsigned)esp_get_free_heap_size(), (unsigned)esp_get_minimum_free_heap_size(),
                   (unsigned)uxTaskGetStackHighWaterMark(NULL), audio_stack(), ui.notice);
        } else if (!strcmp(line, "demo") && !ui.playing) {
            int n = install_demo();
            printf("DEMO id=%d\n", n);
            if (n >= 0) {
                one_song = true;
                start_track(n, 0);
            }
        } else if (!strcmp(line, "play") && !ui.playing) {
            one_song = true;
            start_track(ui.current, 0);
        } else if (!strcmp(line, "pause") && ui.playing)
            toggle();
        else if (!strcmp(line, "stop")) {
            handle(NS_KEY_ESC);
            handle('x');
        } else if (!strncmp(line, "face ", 5)) {
            ui.screen = FACES;
            pose((unsigned)atoi(line + 5) % BUDDY_POSE_COUNT);
        } else if (!strcmp(line, "back"))
            handle(NS_KEY_ESC);
        else if (!strcmp(line, "light"))
            handle('l');
        else if (!strcmp(line, "old-firmware")) {
            const esp_partition_t *p =
                esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL);
            if (p && esp_ota_set_boot_partition(p) == ESP_OK)
                esp_restart();
        }
        fflush(stdout);
    }
}
bool single_test(void) {
    return one_song;
}
void app_main(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(nvs_open("side_a", NVS_READWRITE, &prefs));
    usb_serial_jtag_driver_config_t u = {.rx_buffer_size = 512, .tx_buffer_size = 2048};
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&u));
    usb_serial_jtag_vfs_use_driver();
    ESP_ERROR_CHECK(display_init());
    ui.keyboard = keyboard_init() == ESP_OK;
    ui.pose = BUDDY_SLEEPING;
    for (int y = 0; y < 135; y += 27) {
        paint(&ui, y, stripe);
        ESP_ERROR_CHECK(display_stripe(y, stripe));
    }
    ui.sd = board_sd_mount() == ESP_OK;
    sound_init(&ui);
    player_init();
    scan();
    restore();
    boot = esp_timer_get_time();
    int64_t prev = boot, checkpoint = boot;
    bool valid = false;
    for (;;) {
        int64_t now = esp_timer_get_time();
        ui.ms = (int)(((now - boot) / 1000) % 86400000);
        int dt = (now - prev) / 1000;
        prev = now;
        if (dt > 200)
            dt = 40;
        if (ui.screen == START && ui.ms >= 2400)
            ui.screen = LIVE;
        if (expire && now >= expire) {
            expire = 0;
            ui.notice[0] = 0;
        }
        tick();
        console();
        ns_key_set_nav(1);
        for (int i = 0; i < 10; i++) {
            int key = keyboard_next();
            if (!key)
                break;
            if (audition >= 0)
                audition = -1;
            key_event(key, esp_timer_get_time());
        }
        update_hold(esp_timer_get_time());
        ui.audio = sound_read();
        if (!ui.playing || ui.paused)
            memset(&ui.audio, 0, sizeof ui.audio);
        if (ui.playing && !ui.paused) {
            if (ui.audio.peak > peak)
                peak = ui.audio.peak;
            if (ui.audio.blocks > blocks)
                blocks = ui.audio.blocks;
            if (ui.audio.beats > beats)
                beats = ui.audio.beats;
            active_frames = ui.frames;
        }
        light_update(&ui);
        animate(dt);
        video_tick();
        for (int y = 0; y < 135; y += 27) {
            paint(&ui, y, stripe);
            ESP_ERROR_CHECK(display_stripe(y, stripe));
        }
        if (!valid && now - boot > 3200000 && ui.keyboard && ui.codec) {
            esp_ota_mark_app_valid_cancel_rollback();
            valid = true;
        }
        if (now - checkpoint > 12000000) {
            if (ui.playing && !ui.paused)
                persist();
            checkpoint = now;
        }
        vTaskDelay(pdMS_TO_TICKS(12));
    }
}
