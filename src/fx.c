/* Shared effects: drive, trance gate, ping-pong delay, reverb, pump, volume and limiter. */
#include "dsp.h"
#include <stdlib.h>
#define EACH for (int n = 0; n < BLOCK; n++)
/* 16-step gates. Bit 0 is the first step. */
static const unsigned short gates[GATES] = { 0xffff, 0xffff, 0x6db6 >> 1 | 0x8000, 0xdddd, 0x5555, 0xb6db, 0xf7b7, 0xeeee };
static void get(const float *b, unsigned len, unsigned at, float *o) { EACH o[n] = b[(at + n) & (len - 1)]; }
static void put(float *b, unsigned len, unsigned at, const float *x) { EACH b[(at + n) & (len - 1)] = x[n]; }
void fx_render(Synth *s, float *L, float *R) {
    const Params *p = &s->p; const float st = 1.0f / BLOCK; const unsigned pos = s->pos; s->pos += BLOCK;
    const float drv = 1 + p->drive * p->drive * 14, d0 = s->drv ? s->drv : drv, dd = (drv - d0) * st, comp = 1 / sqrtf(drv); s->drv = drv;
    if (drv > 1.001f || d0 > 1.001f) EACH { float g = d0 + dd * n; L[n] = clip1(L[n] * g * 1.4f) * comp; R[n] = clip1(R[n] * g * 1.4f) * comp; }
    float s16 = (float)(s->beat * 4 - floor(s->beat * 4)); int step = (int)(s->beat * 4) & 15;
    float want = p->gate <= 0 ? 1 : (gates[p->gate & 7] >> step & 1) && s16 < .72f ? 1 : 0;
    float g0 = s->gate_g, g1 = g0 + (want - g0) * .4f; s->gate_g = g1;
    EACH { float g = g0 + (g1 - g0) * n * st; L[n] *= g; R[n] *= g; }

    /* Delay. A new time fades out, jumps and fades in, so tempo changes do not click. */
    float sec = p->echo_sync > 0 ? p->echo_sync * 60 / fmaxf(40, p->bpm) : p->echo_time;
    int target = (int)(fmaxf(.02f, fminf(2.6f, sec)) * SR), jump = abs(target - s->echo_at) > target / 300;
    float f0 = s->echo_fade, f1 = jump ? 0 : fminf(1, f0 + .1f), m0 = s->echo_mix, m1 = m0 + (p->echo - m0) * .05f, a[BLOCK], b[BLOCK], il[BLOCK], ir[BLOCK];
    s->echo_fade = f1; s->echo_mix = m1;
    get(s->echo[0], ECHO_LEN, pos - s->echo_at, a); get(s->echo[1], ECHO_LEN, pos - s->echo_at, b);
    float fb = m1 > .001f ? s->echo_fb > 0 ? fminf(s->echo_fb, ECHO_FB_MAX) : .25f + .55f * m1 : 0, pa = s->echo_x[0], pb = s->echo_x[1]; s->echo_x[0] = a[BLOCK - 1]; s->echo_x[1] = b[BLOCK - 1];
    EACH { float g = f0 + (f1 - f0) * n * st; float x = a[n] * g, y = b[n] * g; il[n] = x; ir[n] = y; }
    float wl[BLOCK], wr[BLOCK]; wl[0] = .8f * il[0] + .2f * pa * f0; wr[0] = .8f * ir[0] + .2f * pb * f0;
    for (int n = 1; n < BLOCK; n++) { wl[n] = .8f * il[n] + .2f * il[n - 1]; wr[n] = .8f * ir[n] + .2f * ir[n - 1]; }      /* repeats get darker */
    EACH { a[n] = (L[n] + R[n]) * .5f + wr[n] * fb; b[n] = wl[n]; }
    EACH { a[n] = fabsf(a[n]) < 1e-9f ? 0 : a[n]; b[n] = fabsf(b[n]) < 1e-9f ? 0 : b[n]; }
    put(s->echo[0], ECHO_LEN, pos, a); put(s->echo[1], ECHO_LEN, pos, b);
    EACH { float m = m0 + (m1 - m0) * n * st; L[n] += il[n] * m; R[n] += ir[n] * m; }
    if (jump && f1 <= 0) s->echo_at = target;

    if (p->reverb > .001f) {
        static const int len[8] = { 1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797 }, al[2] = { 113, 347 };
        float in[BLOCK], d[8][BLOCK], sum[BLOCK], rt = .8f + 5 * p->reverb;
        EACH in[n] = (L[n] + R[n]) * .35f;
        for (int k = 0; k < 2; k++) { float t[BLOCK]; get(s->ap[k], 512, pos - al[k], t); EACH { float v = in[n] - .6f * t[n]; s->ap[k][(pos + n) & 511] = v; in[n] = t[n] + .6f * v; } }
        memset(sum, 0, sizeof sum);
        for (int k = 0; k < 8; k++) {
            float t[BLOCK], g = powf(10, -3.0f * len[k] / (SR * rt)); get(s->rev[k], 4096, pos - len[k], t);
            d[k][0] = (.72f * t[0] + .28f * s->rev_x[k]) * g; for (int n = 1; n < BLOCK; n++) d[k][n] = (.72f * t[n] + .28f * t[n - 1]) * g;
            s->rev_x[k] = t[BLOCK - 1]; EACH sum[n] += d[k][n];
        }
        float mix = p->reverb * .75f;
        for (int k = 0; k < 8; k++) { float w[BLOCK]; EACH { w[n] = in[n] + d[k][n] - .25f * sum[n]; w[n] = fabsf(w[n]) < 1e-9f ? 0 : w[n]; } put(s->rev[k], 4096, pos, w); }
        EACH { L[n] += (d[0][n] - d[2][n] + d[4][n] - d[6][n]) * mix; R[n] += (d[1][n] - d[3][n] + d[5][n] - d[7][n]) * mix; }
    }
    float ph = (float)(s->beat - floor(s->beat)), x = fmaxf(0, 1 - ph / .75f), p0 = s->pump_g, p1 = p0 + (1 - p->pump * x * x - p0) * .3f; s->pump_g = p1;
    const float v0 = s->gain, v1 = v0 + (p->volume * p->level - v0) * .1f; s->gain = v1;
    EACH { float g = (p0 + (p1 - p0) * n * st) * (v0 + (v1 - v0) * n * st); L[n] = clip1(L[n] * g); R[n] = clip1(R[n] * g); }
}
