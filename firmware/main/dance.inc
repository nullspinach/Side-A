// Units for joint offsets are sprite pixels. The floor stays fixed across poses.
typedef struct {
    float x, y, travel, scale, tilt, squash, hop, phase, kick, ground;
    float foot[2], lift[2], heel[2], arm[2], raise[2];
    int face, flip, step, clock, minx, maxx, miny, maxy;
    bool live, hang, spin, peek;
} Move;
static Move move;
static float smooth(float a) {
    return ease(clamp(a));
}
static int step_for(int id) {
    if (id >= 100)
        return (id - 100) / 12;
    if (id >= 36 && id <= 43)
        return (int[]){17, 20, 18, 0, 15, 4, 5, 3}[id - 36];
    if (id == BUDDY_WALKING)
        return 23;
    return (id * 13 + 6) % 25;
}
static Move choreograph(void) {
    bool gallery = s->screen == FACES, full = s->screen == FULL;
    bool art = s->cover && !gallery && !full;
    bool live = s->playing && !s->paused;
    float phase = (gallery && !live ? (s->pose_ms % 2000) * 2 : s->beat_phase) * .001f;
    float t = phase * .25f, b = phase - floorf(phase), a = phase * PI;
    float wave = sinf(a), counter = cosf(a), pulse = sinf(PI * b), swing = sinf(2 * PI * t);
    float age = s->kick_ms * .001f;
    float hit = live && age < .34f ? sinf(PI * age / .34f) : 0;
    float level = gallery && !live ? .7f : clamp(s->audio.level * .014f);
    float impact = .45f + .35f * level + .20f * hit;
    float home = gallery ? 56 : full ? 120 : art ? 167 : 52;
    float ground = gallery ? 111 : full ? 119 : art ? 102 : 104;
    float size = gallery ? 3.00f : full ? 3.30f : art ? 1.74f : 2.66f;
    float travel = gallery ? 11 : full ? 54 : art ? 35 : 11;
    if (s->scene && !gallery)
        travel *= .2f;
    Move m = {.x = home,
              .travel = travel,
              .ground = ground,
              .scale = size,
              .face = s->pose,
              .flip = 1,
              .live = live || gallery,
              .step = step_for(s->pose),
              .kick = hit,
              .phase = phase,
              .minx = full  ? 0
                      : art ? 96
                            : 0,
              .maxx = gallery ? 113
                      : full  ? 240
                      : art   ? 240
                              : 104,
              .miny = gallery ? 6
                      : full  ? 15
                      : art   ? 43
                              : 15,
              .maxy = gallery ? 118
                      : full  ? 126
                              : 109};
    if (!m.live) {
        m.y = ground - 14 * size + 1.2f * sinf(s->ms * .0026f);
        m.tilt = .035f * sinf(s->ms * .002f);
        m.squash = .02f * cosf(s->ms * .0026f);
        m.clock = s->pose_ms;
        m.step = -1;
        return m;
    }
    m.clock = (int)(phase * 500);
    float enter = smooth(t * 12) * smooth((1 - t) * 12);
    float dx = 0, lean = .08f * wave, hop = impact * pulse * 2 + hit * 1.2f;
    float squish = .055f * cosf(2 * a) - hit * .045f;
    for (int i = 0; i < 2; i++) {
        float d = i ? 1 : -1, u = d * wave, v = d * counter, k = fmaxf(0, u);
        float p = fmodf(phase + i, 2.f);
        float foot = 1.4f * u, lift = 1.5f * k, heel = 0, arm = 1, raise = 2 + 2 * v + hit * 2;
        switch (m.step) {
        case 0: { // Moonwalk: a raised heel takes the weight, the flat foot slides back.
            float drift = 1 - 2 * smooth((t - .21f) * 12) + 2 * smooth((t - .71f) * 12);
            dx = -.82f * swing;
            m.flip = drift > 0 ? 1 : -1;
            lean = -.13f * drift;
            hop = .35f * pulse;
            float f = p < 1 ? p : 2 - p;
            foot = -drift * (f - .5f) * 7;
            heel = 2.7f * (smooth((p - .87f) * 7) - smooth((p - 1.85f) * 7));
            lift = 0;
            arm = -u * 2;
            raise = 2 + v * 3;
            break;
        }
        case 1:
            foot = u * 4;
            lift = k * 6;
            arm = -u * 5;
            raise = 4 - v * 4;
            hop = 3 * pulse;
            lean = .18f;
            break;
        case 2:
            foot = d * 3 * counter;
            heel = fmaxf(0, v) * 4;
            lift = k;
            lean = -wave * .16f;
            raise = 3 + u * 3;
            break;
        case 3: {
            float snap = floorf((phase + .06f) * 2);
            float on = fmodf(snap, 2.f);
            lean = (on - .5f) * .31f;
            dx = .2f * (on - .5f);
            hop = 0;
            squish = 0;
            lift = on * 2;
            arm = d * (on ? 2 : -3);
            raise = 3 + d * (on ? 4 : -4);
            break;
        }
        case 4:
            arm = d * 2;
            raise = 3 + fmaxf(0, v) * 10;
            foot = d * 2;
            lean = -.2f * counter;
            hop = pulse;
            break;
        case 5:
            foot = 4 * sinf(2 * a + d * PI * .5f);
            lift = fmaxf(0, v) * 4;
            dx = .5f * wave;
            lean = .1f * counter;
            raise = 3 - u * 3;
            break;
        case 6:
            raise = 5 + 5 * sinf(a + d * 1.2f);
            arm = 1 + 2 * v;
            lean = .15f * counter;
            hop = 1 + wave;
            break;
        case 7:
            lean = .25f * wave;
            squish = .11f * counter;
            hop = 1.6f * (1 - counter);
            raise = 2 + u * 2;
            arm = -2 + v;
            break;
        case 8:
            arm = 3 - 7 * pulse;
            raise = 6 + u * 4;
            lean = .21f * v * d;
            hop = hit * 3;
            squish = .12f * (1 - pulse);
            foot = d * 2;
            break;
        case 9:
            m.spin = true;
            lean = 2 * PI * smooth(t);
            hop = 4 * sinf(PI * t);
            squish = .03f * wave;
            break;
        case 10:
            foot = 5 * v;
            lift = k * 5;
            hop = 4.1f * pulse;
            raise = 2 + 5 * pulse;
            lean = -wave * .12f;
            break;
        case 11:
            foot = d * (3 * counter - 1);
            lift = 3 * k;
            heel = 2 * fmaxf(0, v);
            raise = 4 + u * 2;
            arm = -3 * u;
            dx = .28f * wave;
            break;
        case 12:
            foot = d * 5 * k;
            lift = k * 6;
            lean = -.19f * wave;
            raise = 3 - 4 * u;
            arm = v * 3;
            hop = 2 * pulse;
            break;
        case 13:
            hop = 5 * pulse;
            lift = 1.6f * pulse;
            foot = d * pulse * 3;
            raise = 1 + 8 * pulse;
            squish = .12f - .2f * pulse;
            break;
        case 14:
            lean = .16f * wave;
            foot = 3 * wave;
            heel = 2 * fmaxf(0, v);
            arm = -d * 4 * wave;
            raise = 3 + v * 4;
            dx = -.36f * wave;
            break;
        case 15:
            foot = d * 6 * k;
            lift = 8 * k * k;
            lean = -.27f * wave;
            raise = 3 + 5 * k;
            arm = 2 * k;
            hop = pulse;
            break;
        case 16:
            dx = swing;
            lean = .09f * cosf(2 * PI * t);
            foot = -wave * 3;
            heel = 3 * k;
            lift = k;
            arm = 2;
            raise = 2 + 3 * v;
            hop = 0;
            break;
        case 17:
            lift = 6 * k * k;
            foot = d * 1.5f;
            raise = 5 * k + hit * 3;
            hop = hit * 2;
            squish = .13f * (1 - pulse);
            break;
        case 18:
            foot = -d * 7 * pulse;
            lift = 3 * k;
            arm = -10 * pulse;
            raise = 2 + d + 2 * u;
            hop = 1.7f * pulse;
            break;
        case 19:
            arm = -5 + 1.5f * u;
            raise = 4 + 5 * sinf(2 * a + d * 1.57f);
            lean = .09f * wave;
            hop = hit;
            foot = d;
            break;
        case 20:
            lean = .29f * sinf(2 * a);
            squish = .13f * cosf(2 * a);
            hop = 1.5f * pulse;
            arm = 1;
            raise = 8 + hit * 3;
            break;
        case 21:
            m.peek = true;
            dx = art ? -1.62f * enter : wave * .85f;
            lean = .26f * counter;
            raise = 8 - 3 * u;
            arm = -5;
            hop = pulse;
            break;
        case 22:
            m.hang = true;
            lean = PI + .28f * wave;
            dx = .6f * wave;
            hop = 1.5f * counter + hit;
            break;
        case 23:
            dx = -swing;
            lean = -.15f * cosf(t * 2 * PI);
            foot = 4 * d * sinf(2 * a);
            lift = 4 * fmaxf(0, d * cosf(2 * a));
            arm = -3 * u;
            raise = 3 + u * 4;
            hop = 2 * fabsf(sinf(2 * a));
            break;
        case 24: {
            float hold = smooth(phase * 1.7f);
            lean = -.32f * hold;
            hop = 3 * (1 - hold) * pulse;
            foot = d * 2;
            raise = i ? 10 * hold : 1;
            arm = i ? 3 : -6 * hold;
            lift = i ? 4 * hold : 0;
            squish = 0;
            break;
        }
        }
        m.foot[i] = foot * enter;
        m.lift[i] = lift * enter;
        m.heel[i] = heel * enter;
        m.arm[i] = arm * enter;
        m.raise[i] = raise * enter;
    }
    m.x += travel * dx * enter;
    m.tilt = m.spin ? lean : m.hang ? PI + enter * (lean - PI) : lean * enter;
    m.squash = squish * enter;
    m.hop = hop * (.61f + .39f * impact) * size * enter;
    m.scale = size * (1 - (m.spin ? .20f : m.hang ? .12f : 0) * enter);
    if (art)
        m.scale *= 1 - .13f * clamp(m.hop / 7.f);
    m.y = ground - 14 * m.scale - m.hop;
    if (m.hang)
        m.y = (m.miny + ground) * .5f - m.hop + 4 * wave;
    return m;
}

static void body(const Move *m) {
    // Rotate in fixed point, limiting the work to the visible sprite bounds.
    float u = cosf(m->tilt), v = sinf(m->tilt);
    float sx = 256 * m->flip / (m->scale * (1 + m->squash)), sy = 256 / (m->scale * (1 - m->squash));
    int ax = lroundf(u * sx), ay = lroundf(v * sx), bx = lroundf(-v * sy), by = lroundf(u * sy);
    int x = lroundf(m->x), y = lroundf(m->y), radius = (int)(m->scale * 23) + 1;
    int start = x - radius < 0 ? 0 : x - radius, end = x + radius > 240 ? 240 : x + radius;
    for (int j = top; j < top + 27 && j < m->maxy; j++) {
        if (j < m->miny || abs(j - y) > radius)
            continue;
        int a = 3840 + (start - x) * ax + (j - y) * ay, b = 3840 + (start - x) * bx + (j - y) * by;
        for (int i = start; i < end; i++, a += ax, b += bx) {
            if ((unsigned)a >= 7680 || (unsigned)b >= 7680)
                continue;
            if (i < m->minx || i >= m->maxx)
                continue;

            int ink = pet[(b >> 8) * 30 + (a >> 8)];
            if (ink)
                buf[(j - top) * 240 + i] = ink;
        }
    }
}
static void performer(void) {
    const Move *m = &move;
    int x = lroundf(m->x), y = lroundf(m->y), floor_y = (int)m->ground;
    float z = m->scale;
    int w = (int)(z * 10);
    left = m->minx;
    right = m->maxx;
    clip_y = m->miny;
    clip_end = m->maxy;
    if (!m->hang) {
        int span = w - (int)(m->hop * .6f);
        box(x - span, floor_y + 2, span * 2, 2, D);
        box(x - span / 2, floor_y + 2, span, 1, M);
    } else {
        for (int d = -1; d <= 1; d += 2) {
            int u = x + d * 4 * z, v = y - 9 * z;
            line((m->minx + m->maxx) / 2 + d * 9, m->miny, u, v, 2, A);
            disk(u, v, 4, B);
            disk(u, v, 2, H);
        }
    }
    if (m->step == 0 || m->step == 23)
        for (int i = 0; i < 3; i++) {
            int u = x + m->flip * (w + 3 + i * 4);
            line(u, y + 5 + i * 4, u + m->flip * (4 + i * 3), y + 5 + i * 4, 1, i == 1 ? H : A);
        }
    body(m);
    if (!m->hang && !m->spin) {
        for (int i = 0; i < 2; i++) {
            int d = 2 * i - 1;
            int toe = x + lroundf(z * (d * 5 + m->foot[i]));
            int sole = floor_y - lroundf(m->hop + z * m->lift[i]), heel = lroundf(z * m->heel[i]);
            int leg = x + d * 5 * z, knee = (toe + leg) / 2 + z * (m->lift[i] * .32f + m->squash * 7);
            int hip = y + 9 * z, ky = (hip + sole) / 2 - 1;
            line(leg, hip, knee, ky, 3, M);
            line(knee, ky, toe, sole - 2 - heel / 2, 3, M);
            int width = (int)(2.45f * z) + 1, dir = m->step == 0 ? m->flip : d;
            int u = toe - dir * width, v = toe + dir * width;
            if (m->step == 0 && heel > 0) {
                // Keep the front tip planted through the transfer of weight.
                float before = floorf(m->phase);
                int anchor = (int)lroundf(-.82f * m->travel * sinf(before * PI * .5f));
                int center = (m->minx + m->maxx) / 2;
                int planted = center + anchor + (int)lroundf(z * (d * 5 - 3.5f * dir)) + dir * width;
                int fix = (int)lroundf(clamp(heel / (2.7f * z)) * (planted - v));
                if (fix > width)
                    fix = width;
                if (fix < -width)
                    fix = -width;
                toe += fix;
                u += fix;
                v += fix;
            }
            line(u - 1, sole - 5 - heel, v - 1, sole - 5, 7, B);
            line(u, sole - 4 - heel, v, sole - 4, 4, H);
            line(u, sole - heel, v, sole, 1, W);
            box(toe, sole - 4 - heel / 2, 3, 1, W);
            int elbow = x + d * (w + 1), ey = y + 7 * z;
            int wrist = x + d * (int)(z * (11.4f + m->arm[i]));
            int wy = y + z * (7 - m->raise[i]);
            int r = z < 2 ? 4 : 5;
            line(x + d * 8 * z, y + 7 * z, elbow, ey, 4, B);
            line(elbow, ey, wrist, wy, 4, B);
            line(x + d * 8 * z, y + 7 * z, elbow, ey, 2, M);
            line(elbow, ey, wrist, wy, 2, M);
            disk(wrist, wy, r + 1, B);
            disk(wrist, wy, r, A);
            box(wrist - 2, wy - r + 1, 3, 2, W);
            if (m->step == 4 && m->raise[i] > 7)
                box(wrist - 1, wy - r - 4, 3, 6, W);
            if (m->step == 19)
                line(wrist, wy, wrist - d * 6, wy - 8, 2, W);
        }
    }
    if (m->live && !m->spin && !m->hang) {
        for (int k = 0; k < 3; k++) {
            float f = fmodf(m->phase * .5f + k * .334f, 1.f);
            int u = x + (k == 1 ? -1 : 1) * (w + 9 + 4 * sinf(f * 4)), v = y + 8 - (int)(f * z * 15);
            if (u < m->minx + 4 || u > m->maxx - 6 || v < m->miny + 4 || v > floor_y - 6)
                continue;
            if (!k)
                note2(u, v, H);
            else
                star(u, v, 1 + (int)(m->kick * 3 + f * 2), k == 1 ? A : W);
        }
    }
    left = 0;
    right = 240;
    clip_y = 0;
    clip_end = 135;
}
static void prepare_move(void) {
    if (top)
        return;
    move = choreograph();
    headset(0, A);
    sprite30(move.face, move.clock, pet);
}
