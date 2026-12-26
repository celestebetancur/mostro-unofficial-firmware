/* Two engines that play stored sound: a granular cloud and a wavetable. The material is tables.bin (tools/make_tables.py). */
#include "dsp.h"
#include <stdio.h>
#include <stdlib.h>
#define EACH for (int n = 0; n < BLOCK; n++)
#define SRC 65536
static int16_t *grain_src, *wave_src, *captured; static unsigned cap_pos;   /* captured: the last 1.4 s played on another engine */

int tables_load(void) {                         /* once. Returns 0 when the file is missing, and both engines stay silent */
    static int ok = -1; if (ok >= 0) return ok;
    const size_t g = 8 * SRC, w = 8 * 16 * 8 * 1024; char magic[4]; const char *e = getenv("MOSTRO_TABLES"); FILE *f = fopen(e ? e : "tables.bin", "rb");
    grain_src = calloc(g + w + SRC, 2); wave_src = grain_src + g; captured = wave_src + w;
    ok = f && fread(magic, 4, 1, f) == 1 && !memcmp(magic, "MTB1", 4) && fread(grain_src, 2, g + w, f) == g + w; if (f) fclose(f);
    if (!ok) memset(grain_src, 0, (g + w) * 2);
    memcpy(captured, grain_src, SRC * 2); return ok;
}
/* Pauses are skipped, or the captured sound would be silence 1.4 s after the last note. */
void capture(const float *L, const float *R) { float pk = 0; EACH pk = fmaxf(pk, fabsf(L[n] + R[n])); if (pk < .01f) return; EACH { float x = (L[n] + R[n]) * 12000; captured[cap_pos++ & (SRC - 1)] = (int16_t)fmaxf(-32000, fminf(32000, x)); } }

static float rnd(Synth *s) { s->rnd = s->rnd * 1664525 + 1013904223; return (s->rnd >> 8) * (1.0f / 16777216); }
static void lanes(vf *L, vf *R, float l[4][BLOCK], float r[4][BLOCK]) { EACH { L[n] = (vf){ l[0][n], l[1][n], l[2][n], l[3][n] }; R[n] = (vf){ r[0][n], r[1][n], r[2][n], r[3][n] }; } }

/* pos 0..1 is the place in the sound, size 0..1 is 12 to 480 ms. */
void grains(Synth *s, int gi, vf hz, float pos, float size, vf *L, vf *R) {
    const Params *p = &s->p; float l[4][BLOCK], r[4][BLOCK]; memset(l, 0, sizeof l); memset(r, 0, sizeof r);
    const int src = p->table < 0 || p->table > 8 ? 0 : p->table; const int16_t *b = src == 8 ? captured : grain_src + src * SRC;
    const float sec = .012f * powf(40, size), over = 1.2f + 3.6f * p->dens, dw = BLOCK / (sec * SR), norm = 2.1f / sqrtf(over) / 32768;
    for (int k = 0; k < 4; k++) {
        const int i = gi * 4 + k; Voice *v = &s->v[i]; if (v->note < 0) continue;
        if (v->fresh) { v->fresh = 0; memset(s->gr[i], 0, sizeof s->gr[i]); s->gnext[i] = 0; }
        s->gnext[i] -= (float)BLOCK / SR;
        if (s->gnext[i] <= 0) for (int j = 0; j < GRAINS; j++) {
            Grain *g = &s->gr[i][j]; if (g->dw > 0) continue;
            float at = pos * .98f + p->spray * .5f * (rnd(s) - .5f), o = rnd(s), pan = (rnd(s) * 2 - 1) * (.3f + .6f * p->spray), m = (1 + (rnd(s) - .5f) * .014f * (.3f + p->spray)); at -= floorf(at);
            if (o < p->accent * .5f) m *= 2; else if (o < p->accent * .7f) m *= 1.5f;       /* accent: how often a grain jumps up */
            *g = (Grain){ (uint32_t)(at * 4294967040.0f), (uint32_t)(fminf(24, hz[k] * m / 261.6256f) * 65536), 0, dw, norm * (1 - pan), norm * (1 + pan) };
            s->gnext[i] = fmaxf(0, s->gnext[i] + sec / over * (1 + p->spray * (rnd(s) - .5f))); break;
        }
        for (int j = 0; j < GRAINS; j++) {
            Grain *g = &s->gr[i][j]; if (g->dw <= 0) continue;
            uint32_t ph = g->pos, inc = g->inc; int x[BLOCK];
            EACH { int a = b[ph >> 16], c = b[((ph >> 16) + 1) & (SRC - 1)]; x[n] = a + ((c - a) * (int)((ph & 0xffff) >> 1) >> 15); ph += inc; }
            float w1 = fminf(1, g->w + g->dw), e0 = 4 * g->w * (1 - g->w), e1 = 4 * w1 * (1 - w1), de = (e1 - e0) / BLOCK;
            const float gl = g->gl, gr = g->gr;
            EACH { float y = x[n] * (e0 + de * n); l[k][n] += y * gl; r[k][n] += y * gr; }
            g->pos = ph; g->w = w1; if (w1 >= 1) g->dw = 0;
        }
    }
    lanes(L, R, l, r);
}

/* Up to four detuned readers per voice. The frame slides within a block, so sweeps are smooth. */
void waves(Synth *s, int gi, vf hz, float pos, vf *L, vf *R) {
    const Params *p = &s->p; float l[4][BLOCK], r[4][BLOCK]; memset(l, 0, sizeof l); memset(r, 0, sizeof r);
    const int16_t *tab = wave_src + (p->table < 0 || p->table > 7 ? 0 : p->table) * 16 * 8 * 1024; const float fat = p->accent;
    static const float det[4] = { -.35f, .38f, 1, -.95f }, pan[4] = { -.5f, .5f, .9f, -.9f }; const int count = fat > .01f ? 4 : 1;
    float to = pos * 14.99f, from = s->wpos[gi]; if (from < 0) from = to;
    s->wpos[gi] = to; int f = (int)from; f = f > 14 ? 14 : f; int m = (int)(fmaxf(0, fminf(1, from - f)) * 32767), m1 = (int)(fmaxf(0, fminf(1, to - f)) * 32767), dm = (m1 - m) / BLOCK;
    for (int k = 0; k < 4; k++) {
        const int i = gi * 4 + k; if (s->v[i].note < 0) continue;
        if (s->v[i].fresh) { s->v[i].fresh = 0; if (s->va[gi].amp[k] <= 0) for (int c = 0; c < 4; c++) s->wph[i][c] = c * 0x35a7b3c1u; }
        int o = 0; while (o < 7 && (440 >> o) * hz[k] > 19000) o++;
        const int16_t *a = tab + (f * 8 + o) * 1024, *b = a + 8 * 1024; const float g = (count > 1 ? 2.1f : 3.4f) / 32768;
        for (int c = 0; c < count; c++) {
            uint32_t ph = s->wph[i][c]; const uint32_t d = (uint32_t)(hz[k] * (1 + (count > 1 ? det[c] * fat * .016f : 0)) * (4294967296.0f / SR)); int x[BLOCK], w = m;
            EACH { int q = ph >> 22, e = (q + 1) & 1023, fr = ph >> 7 & 0x7fff, u = a[q] + ((a[e] - a[q]) * fr >> 15), v = b[q] + ((b[e] - b[q]) * fr >> 15); x[n] = u + ((v - u) * w >> 15); w += dm; ph += d; }
            const float gl = g * (1 - (count > 1 ? pan[c] : 0)), gr = g * (1 + (count > 1 ? pan[c] : 0)); EACH { l[k][n] += x[n] * gl; r[k][n] += x[n] * gr; }
            s->wph[i][c] = ph;
        }
    }
    lanes(L, R, l, r);
}
