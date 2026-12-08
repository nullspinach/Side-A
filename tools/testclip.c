#include <stdio.h>
#include <math.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#define PI 3.14159265f
float x, y, t;
float sq(float a) {
    return a * a;
}
int star(float u, float v, float w) {
    return (sqrtf(fabsf(x - u)) + sqrtf(fabsf(y - v))) < sqrtf(w);
}
int flower(float u, float v, float r, float a, int col, int base) {
    float dx = x - u, dy = y - v, d = sqrtf(dx * dx + dy * dy) / r;
    if (d > 1.03)
        return base;
    if (d < .45f) {
        if ((sq(fabsf(dx) - .14 * r) + sq(dy + .05 * r) * .3) < .004 * r * r)
            return 0xfff7cc;
        if (d > .24 && d < .29 && dy > r * .16)
            return 0xfff7cc;
        return 0x171631;
    }
    float f = cosf(8 * (atan2f(dy, dx) + a));
    if (d < .78 + .22 * f)
        return col;
    return base;
}
int pixel(void) {
    int col = y < 39 ? 0x201447 : 0x362578;
    float p = x - 41.5f, q = y - 39;
    float m = sqrtf(p * p + q * q);
    if (m < 33)
        col = 0x6e4aba;
    if (m < 31)
        col = 0xff7858;
    if (m < 26)
        col = 0xffb24f;
    if (m < 22)
        col = 0xffeb82;
    if (y > 35 && y < 60 && ((int)(y - t * 6 / PI + 60)) % 3 == 0)
        col = 0x4a2362;
    for (int k = 0; k < 17; k++) {
        float u = fmodf(k * 31.f + 4, 84), v = fmodf(k * 7.f + 5, 28);
        if (star(u, v, 1.4f + 1.2f * cosf(t * 2 + k)))
            col = 0xfffbcd;
    }
    if (star(12, 17, 5 + sin(t) * 2) || star(71, 11, 4 - cos(t)))
        col = 0xf8ffbf;
    for (int k = 0; k < 7; k++) {
        float w = 42 + k * 6 + sinf(t + .068 * x + k * .8f) * (6 - k * .3f) + 2 * cosf(t * 2 - .1 * x);
        if (y > w)
            col = (int[]){0x643aab, 0x412282, 0x1b1643, 0x0a302d, 0x086646, 0x09282a, 0x081c23}[k];
        if (y > w && y < w + 1.2f)
            col = k < 3 ? 0xe294ed : 0x9ad645;
    }
    float fx = 42 + sinf(t) * 5, fy = 37 + 3 * sinf(2 * t);
    if (y > fy && fabsf(x - (fx + sin((y - fy) * .12) * 3)) < 1.8f)
        col = 0xd3ff4c;
    if (sq((x - fx + 8) / 10) + sq((y - 59 - .51 * (x - fx + 8)) / 4) < 1)
        col = 0xcaff38;
    if (sq((x - fx - 10) / 10) + sq((y - 58 + .51 * (x - fx - 10)) / 4) < 1)
        col = 0xcaff38;
    col = flower(fx, fy, 21 + 1.5 * cosf(4 * t), -t * .25, 0xd2ff38, col);
    col = flower(11 + 2 * sin(t), 64 + 2 * cos(t * 2), 12, t * .25, 0xff735e, col);
    col = flower(72 + 2 * cos(t), 58 + 2 * sin(t * 2), 11, -t * .25, 0xffeed2, col);
    if (star(26, 72, 4 + cos(t)) || star(63, 70, 3 + sin(t)))
        col = 0xfffecc;
    return col;
}
int main() {

#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    for (int k = 0; k < 40; k++) {
        t = k * 2 * PI / 40;
        for (int j = 0; j < 168; j++)
            for (int i = 0; i < 168; i++) {
                x = i * .5f;
                y = j * .5f;
                int c = pixel();
                putchar(c >> 16);
                putchar(c >> 8);
                putchar(c);
            }
    }
}
