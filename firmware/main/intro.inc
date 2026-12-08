// Spin-in. Each row is a scanline of the custom sleeve lettering.
static void word(int x, int y, const char *label, int width, int height, int ink) {
    static const char alphabet[] = "NULSPIACH";
    static const uint8_t cuts[][9] = {
        {99, 115, 123, 123, 111, 111, 103, 99, 99}, {99, 99, 99, 99, 99, 99, 99, 127, 62},
        {96, 96, 96, 96, 96, 96, 96, 127, 127},     {62, 127, 96, 124, 62, 31, 3, 127, 62},
        {126, 127, 99, 99, 127, 126, 96, 96, 96},   {127, 127, 28, 28, 28, 28, 28, 127, 127},
        {28, 62, 62, 54, 119, 99, 127, 127, 99},    {62, 127, 99, 96, 96, 96, 99, 127, 62},
        {99, 99, 99, 127, 127, 99, 99, 99, 99}};
    int amount = strlen(label);
    for (int k = 0; k < amount; k++) {
        const uint8_t *g = cuts[strchr(alphabet, label[k]) - alphabet];
        int u = x + width * k / amount, w = x + width * (k + 1) / amount - u - 2;
        for (int j = 0; j < height; j++) {
            if (y + j < top || y + j >= top + 27)
                continue;
            int skew = (height - j) / 5, row = g[j * 9 / height];
            for (int i = 0; i < 7; i++)
                if (row & (64 >> i))
                    box(u + skew + i * w / 7, y + j, (i + 1) * w / 7 - i * w / 7, 1, ink);
        }
    }
}
static void sparkle(int x, int y, int size, int color) {
    for (int i = -size; i <= size; i++) {
        int w = (size - abs(i)) * (size - abs(i)) / (size * 2 + 1);
        box(x - w, y + i, 2 * w + 1, 1, color);
    }
}
static void intro(int t) {
    float q = ease(clamp((t - 820) / 530.f)), rise = ease(clamp((t - 90) / 410.f));
    float hit = clamp((t - 570) / 440.f), wave = sinf(hit * PI);
    int x = 120 - roundf(73 * q), y = 67 + (int)(86 * (1 - rise)) + roundf(wave * 4);
    int radius = roundf(61 * ease(clamp(t / 510.f)) + wave * 8 - 11 * q);
    int lime = A, coral = H, paper = W;
    if (t < 505) {
        int w = roundf(sinf(PI * clamp(t / 505.f)) * 100);
        box(120 - w, 67, w * 2, 1, lime);
        for (int i = 0; i < 11; i++) {
            int h = (int)(w * .26f * (.5f + .5f * cosf(i * 2.2f + t * .021f)));
            box(118 + (i - 5) * 7, 67 - h, 4, h * 2 + 1, paper);
        }
    }
    if (radius > 2) {
        disk(x, y, radius, lime);
        disk(x, y, radius - 2, B);
        for (int j = top; j < top + 27; j++)
            for (int i = 0; i < x + radius && i < 240; i++) {
                int a = i - x, b = j - y, r2 = a * a + b * b;
                if (r2 > (radius - 3) * (radius - 3) || r2 < 49)
                    continue;
                int r = (int)sqrtf(r2);
                if ((r & 3) == 1)
                    buf[(j - top) * 240 + i] = (abs(a + b) < 13 || abs(a - b) < 9) ? M : D;
            }
        for (int k = 0; k < 2; k++) {
            float angle = .0057f * t + k * PI;
            disk(x + (radius - 2) * cosf(angle), y + (radius - 2) * sinf(angle), 3, coral);
        }
    }
    if (t > 110) {
        int sz = roundf(126 - 26 * q + 12 * wave);
        int lift = roundf(25 * (1 - ease(clamp((t - 300) / 310.f))));
        headset(lift, A);
        int face = t < 540    ? BUDDY_SLEEPING
                   : t < 910  ? BUDDY_SURPRISED
                   : t < 1550 ? BUDDY_HAPPY
                              : BUDDY_WINK;
        buddy_render(face, t < 1550 ? t : t - 1330, false, x - sz / 2, y - sz / 2, sz, top, buf);
    }
    if (t > 565 && t < 1060) {
        for (int k = 0; k < 10; k++) {
            float a = k * PI / 5 + .2f, r = 46 + hit * 48;
            int len = (int)(wave * 15);
            line(x + r * cosf(a), y + r * sinf(a), x + (r + len) * cosf(a), y + (r + len) * sinf(a), 2,
                 k % 3 ? lime : coral);
        }
    }
    if (t > 860) {
        int dx = roundf(145 * (1 - ease(clamp((t - 860) / 505.f))));
        int dx2 = roundf(145 * (1 - ease(clamp((t - 975) / 495.f))));
        word(107 + dx, 30, "NULL", 112, 35, paper);
        word(104 + dx2, 68, "SPINACH", 126, 28, lime);
        if (t > 1360) {
            int w = roundf(123 * ease(clamp((t - 1360) / 290.f)));
            left = 105;
            right = 105 + w;
            box(105, 104, 47, 13, coral);
            text(111, 107, "SIDE A", B);
            for (int k = 0; k < 17; k++) {
                int h = 2 + roundf(4 * (1 + sinf(k * .8f + t * .013f)));
                box(159 + 4 * k, 110 - h / 2, 2, h, paper);
            }
            left = 0;
            right = 240;
        }
    }
    if (t > 1230) {
        sparkle(89, 27, 7 + (int)(3 * sinf(t * .01f)), paper);
        sparkle(14, 105, 5, coral);
        sparkle(226, 23, 5, coral);
    }
    if (t > 2190) {
        int w = roundf(260 * ease(clamp((t - 2190) / 210.f)));
        for (int j = top; j < top + 27; j++) {
            int u = w - (j / 7);
            box(0, j, u, 1, B);
            box(u, j, 4, 1, lime);
        }
    }
}
