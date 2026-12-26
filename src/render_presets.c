/* Render built-in presets as raw stereo floats: hold a note 1.2 s, release, 2.5 s in all.
 * "s1" or "s2" renders one engine of a layer alone, "qa" prints a check of each sound over the keyboard.
 * With "phrase", play a short phrase instead. Two more arguments pick a range of presets. Used by tools/check_presets.py. */
#include "presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define ALL (FACTORY + LAYERED)
/* Built-in sound k: 0 to 199, then the layers. solo 1 or 2 leaves only the main or the second engine. Returns the lowest key. */
static int load(Synth *s, int k, int solo) {
    synth_init(s, 4); if (k < FACTORY) { s->p = factory[k].p; s->p.level = factory_level[k]; return 60 + 12 * factory[k].octave; }
    const Layered *y = &layered[k - FACTORY]; s->p = y->p; s->p.level = layered_level[k - FACTORY]; s->layer = (Layer){ 1, y->under, y->mix, y->q }; s->layer.p.level = layer_trim[k - FACTORY];
    if (solo) { s->layer.mix = solo - 1; s->p.level = 1; s->layer.p.level = 1; } return 60 + 12 * y->octave;
}
/* One line per sound: number, then for a low, middle and high key and a chord the loudest 200 ms in dB, then peak, DC, seconds to silence, voices left on. */
static void qa(int from, int to) {
    static Synth s; float L[BLOCK], R[BLOCK]; const int hz = SR / BLOCK, w = hz / 5; static float e[3 * SR / BLOCK + 1];
    for (int k = from; k < to; k++) {
        float pk = 0, tail = 0; double dc = 0; int left = 0, bad = 0; long n = 0; printf("%d", k);
        for (int c = 0; c < 4; c++) {
            const int base = load(&s, k, 0), keys[4] = { 0, 12, 23, 0 }; float px = 0; int quiet = 0, m = 0, up = 0;
            if (s.p.attack > 1.5f) s.p.attack = 1.5f;
            if (s.layer.on && s.layer.p.attack > 1.5f) s.layer.p.attack = 1.5f;
            for (int i = 0; i < hz / 10; i++) { perf_tick(&s); synth_render(&s, L, R); }
            for (int i = 0; i < 42 * hz; i++) {
                if (!i) { perf_on(&s, base + keys[c], 100); if (c == 3) { perf_on(&s, base + 3, 100); perf_on(&s, base + 7, 100); } }
                if (i == 2 * hz) { up = i; perf_off(&s, base + keys[c]); if (c == 3) { perf_off(&s, base + 3); perf_off(&s, base + 7); } }
                perf_tick(&s); synth_render(&s, L, R); float q = 0, h = 0;
                for (int j = 0; j < BLOCK; j++) { float x = (L[j] + R[j]) * .5f, y = (x - px) * 1.5f + x * .6f; px = x; q += y * y; h = fmaxf(h, fmaxf(fabsf(L[j]), fabsf(R[j]))); bad += !isfinite(L[j] + R[j]); if (i < 2 * hz) { dc += x; n++; } }
                if (i < 3 * hz) e[m++] = q;
                pk = fmaxf(pk, h); quiet = h < 1e-3f ? quiet + 1 : 0;
                if (up && quiet > hz * 3) { tail = fmaxf(tail, (i - up - quiet) / (float)hz); break; }
                if (i == 42 * hz - 1) tail = 99;
            }
            float top = 0, sum = 0; for (int i = 0; i < m; i++) { sum += e[i]; if (i >= w) sum -= e[i - w]; top = fmaxf(top, sum); }
            for (int i = 0; i < voices(&s); i++) left += s.v[i].gate && s.v[i].note >= 0;
            printf(" %.1f", 10 * log10f(top / (w * BLOCK) + 1e-12f));
        }
        printf(" %.3f %.4f %.1f %d %d\n", pk, fabs(dc / n), tail, left, bad);
    }
}
int main(int argc, char **argv) {
    const int from = argc > 3 ? atoi(argv[2]) : 0, to = argc > 3 ? atoi(argv[3]) : ALL, solo = argc > 1 && argv[1][0] == 's' ? argv[1][1] - '0' : 0;
    if (argc > 1 && argv[1][0] == 'q') { qa(from, to); return 0; } if (argc > 1 && argv[1][0] != 'p') argc = 1;
    static Synth s; float L[BLOCK], R[BLOCK], o[2 * BLOCK]; const int hz = SR / BLOCK;
    for (int k = from; k < to; k++) {
        int base = load(&s, k, solo); if (argc < 2 && s.p.attack > 2) s.p.attack = 1; if (argc < 2 && s.layer.p.attack > 2) s.layer.p.attack = 1;  /* long risers must be levelled at their top */
        int drum = s.p.engine == ENG_DRUM;
        for (int i = 0; i < hz / 10; i++) { perf_tick(&s); synth_render(&s, L, R); }          /* let volume and delay settle */
        static const int ph[4] = { 0, 7, 12, 3 }, kit[8] = { 0, 6, 10, 6, 3, 6, 10, 11 };
        for (int i = 0; i < hz * 5 / 2; i++) {
            if (argc > 1 && drum) { int st = hz / 6; if (i % st == 0) { int n = i / st % 8; perf_on(&s, base + kit[n], 110); if (n == 4) perf_on(&s, base, 110); } }
            else if (argc > 1 && s.p.arp) { if (!i) { perf_on(&s, base, 100); if (s.p.arp != ARP_ACID && s.p.arp != ARP_ROLL) { perf_on(&s, base + 3, 100); perf_on(&s, base + 7, 100); } }
                if (i == hz * 2) { perf_off(&s, base); perf_off(&s, base + 3); perf_off(&s, base + 7); } }
            else if (argc > 1) for (int n = 0; n < 4; n++) { int on = n * hz * 35 / 100, off = n == 3 ? hz * 19 / 10 : on + hz * 3 / 10;
                if (i == on) perf_on(&s, base + ph[n], 100);
                if (i == off) perf_off(&s, base + ph[n]); }
            else { if (!i) perf_on(&s, base, 100); if (i == hz * 6 / 5) perf_off(&s, base); }
            perf_tick(&s); synth_render(&s, L, R);
            for (int n = 0; n < BLOCK; n++) { o[2 * n] = L[n]; o[2 * n + 1] = R[n]; } fwrite(o, 4, 2 * BLOCK, stdout);
        }
    }
    return 0;
}
