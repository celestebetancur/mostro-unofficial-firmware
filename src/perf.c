/* Keys to notes: chords, latch, arpeggiator and acid patterns, all on one clock. */
#include "synth.h"
#include <math.h>
#include <string.h>
static const signed char chords[CHORD_SCALE][5] = {         /* count, then semitones */
    { 1, 0 }, { 4, 0, 3, 7, 12 }, { 4, 0, 4, 7, 12 }, { 3, 0, 7, 12 }, { 2, 0, 12 }, { 3, 0, 12, 24 }, { 4, 0, 3, 7, 10 }, { 3, -12, 0, 7 } };
typedef struct { signed char n[16]; unsigned short on, acc, sld; } Pattern;     /* bit 0 is step 1 */
static const Pattern lines[PATTERNS - 1] = {
    { { 0,0,12,0, 0,3,0,12, 0,0,10,0, 12,0,3,7 }, 0xffff, 0x1244, 0x4882 },
    { { 0,12,0,0, 15,0,0,12, 0,10,0,0, 7,0,3,0 }, 0xf7bb, 0x1112, 0x2210 },
    { { 0,0,0,12, 0,0,1,0, 0,0,0,12, 0,13,1,0 }, 0xffff, 0x2848, 0x6048 },
    { { 0,0,7,0, 0,12,0,7, 0,0,7,0, 0,12,10,7 }, 0xedb7, 0x2124, 0x8080 },
    { { 0,3,7,12, 0,3,7,12, 0,3,7,10, 0,3,7,10 }, 0xffff, 0x8888, 0x4444 },
    { { 0,0,24,0, 12,0,0,24, 0,12,0,0, 24,0,12,3 }, 0xffff, 0x1094, 0x5222 },
    { { 0,-12,0,0, 3,0,-12,0, 5,0,0,3, 0,-12,0,12 }, 0xdf7f, 0x8110, 0x0888 },
    { { 0,0,0,0, 0,0,0,0, 0,0,0,0, 12,10,7,3 }, 0xf6db, 0x9249, 0x7000 } };

static unsigned next(unsigned *r) { *r = *r * 1664525 + 1013904223; return *r >> 16; }
static Pattern random_line(unsigned seed) {
    static const signed char pool[12] = { 0, 0, 0, 12, 3, 7, 10, 12, -12, 0, 1, 15 }; Pattern x = { .on = 1 }; unsigned r = seed * 2654435761u + 1;
    for (int i = 0; i < 16; i++) { x.n[i] = i ? pool[next(&r) % 12] : 0; x.on |= (next(&r) % 100 < 82) << i; x.acc |= (next(&r) % 100 < 30) << i; x.sld |= (next(&r) % 100 < 28) << i; }
    return x;
}
static void play(Synth *s, int note, int vel) { if (s->nsound < 8) s->sounding[s->nsound++] = note; synth_note_on(s, note, vel); }
static void quiet(Synth *s) { for (int i = 0; i < s->nsound; i++) synth_note_off(s, s->sounding[i]); s->nsound = 0; if (s->cur_arp == ARP_ACID) synth_acid_off(s); }
/* The notes of the chosen chord on this key. In scale: every second step from the key, so C major gives C, Dm, Em, F... A key outside
 * the scale builds up from the nearest scale notes at least a third apart. Returns the count. */
static int chord_notes(const Synth *s, int note, int *o) {
    if (s->cur_chord < CHORD_SCALE) { const signed char *c = chords[s->cur_chord < 0 ? 0 : s->cur_chord]; for (int i = 0; i < c[0]; i++) o[i] = note + c[i + 1]; return c[0]; }
    const int mask = s->cur_key & 0xfff ? s->cur_key & 0xfff : 0xab5, root = s->cur_key >> 12;
#define IN(n) (mask >> (((n) - root) % 12 + 12) % 12 & 1)
    const int inside = IN(note); int n = note; o[0] = note;
    for (int i = 1; i < 4; i++) {
        if (inside) for (int k = 0; k < 2; k++) do n++; while (!IN(n));
        else { n += 3; while (!IN(n)) n++; }
        o[i] = n;
    }
#undef IN
    if (s->cur_chord == CHORD_SCALE) o[3] = note + 12;
    return 4;
}
static void chord(Synth *s, int note, int vel) {
    int c[5], n = chord_notes(s, note, c);
    for (int i = 0; i < n; i++) { if (vel) synth_note_on(s, c[i], vel - (i ? vel / 6 : 0)); else synth_note_off(s, c[i]); }
}
/* A new engine, arpeggio or chord releases what was sounding, before any new note. */
static void sync(Synth *s) {
    const Params *p = &s->p; const int drum = p->engine == ENG_DRUM, arp = drum ? 0 : p->arp, ch = drum || p->chord < 0 || p->chord >= CHORDS ? 0 : p->chord, key = ch < CHORD_SCALE ? s->cur_key : s->key;     /* drums: one key, one hit */
    if (arp == s->cur_arp && ch == s->cur_chord && key == s->cur_key && p->engine == s->cur_engine && (s->layer.on ? LAYER_VOICES : 0) == s->limit) { synth_switch(s); return; }
    quiet(s); synth_all_off(s); synth_switch(s); if (!arp) { s->nkeys = 0; s->phys = 0; }
    s->cur_arp = arp; s->cur_chord = ch; s->cur_key = key; s->step = -1;
}
void perf_off(Synth *s, int note) {
    sync(s);
    if (s->phys > 0) s->phys--;
    if (s->p.latch && s->cur_arp) return;
    int k = 0; for (int i = 0; i < s->nkeys; i++) if (s->keys[i] != note) s->keys[k++] = s->keys[i];
    s->nkeys = k; if (!s->cur_arp) chord(s, note, 0); else if (!k) quiet(s);
}
void perf_panic(Synth *s) { quiet(s); synth_all_off(s); s->nkeys = s->phys = 0; }
void perf_on(Synth *s, int note, int vel) {
    sync(s); if (vel <= 0) { perf_off(s, note); return; }
    if (s->p.latch && s->cur_arp && !s->phys) s->nkeys = 0;       /* a new hand position replaces the latched one */
    s->phys++; if (!s->nkeys && !s->clocked) { s->beat = 0; s->step = -1; s->idx = 0; }
    int k = 0; while (k < s->nkeys && s->keys[k] != note) k++;
    if (k == s->nkeys && s->nkeys < 16) { while (k > 0 && s->keys[k - 1] > note) { s->keys[k] = s->keys[k - 1]; k--; } s->keys[k] = note; s->nkeys++; }
    if (!s->cur_arp) chord(s, note, vel);
}
static void arp_step(Synth *s, int step) {
    const Params *p = &s->p; int n = s->nkeys;
    if (p->arp == ARP_ACID) {
        Pattern x = p->pattern >= PATTERNS - 1 ? random_line(p->seed) : lines[p->pattern < 0 ? 0 : p->pattern];
        int len = p->steps < 1 || p->steps > 16 ? 16 : p->steps, i = step % len, was = (i + len - 1) % len;
        if (!(x.on >> i & 1)) { synth_acid_off(s); return; }
        int c[5], m = chord_notes(s, s->keys[n - 1] + x.n[i], c);
        for (int k = 0; k < m; k++) synth_acid(s, k, c[k], x.acc >> i & 1, (x.sld >> was & 1) && (x.on >> was & 1), 1 / sqrtf(m));
        return;
    }
    quiet(s);
    if (p->arp == ARP_ROLL) { if (step % 4) play(s, s->keys[0], step % 4 == 2 ? 110 : 90); return; }   /* the kick owns the beat */
    int keys[32]; memcpy(keys, s->keys, sizeof s->keys);
    if (s->cur_chord >= CHORD_SCALE) {          /* not the fixed chords, so saved sounds stay the same: spread each key's chord over the arpeggio, sorted and without repeats */
        int m = 0;
        for (int k = 0; k < n && m < 28; k++) {
            int c[5], e = chord_notes(s, s->keys[k], c); if (s->cur_chord == CHORD_SCALE) e = 3;       /* the octaves come from the arpeggio */
            for (int q = 0; q < e; q++) { int a = 0; while (a < m && keys[a] < c[q]) a++; if (a < m && keys[a] == c[q]) continue; memmove(keys + a + 1, keys + a, (m - a) * sizeof *keys); keys[a] = c[q]; m++; }
        }
        n = m;
    }
    int oct = p->arp == ARP_WIDE ? 3 : p->arp == ARP_UPDOWN || p->arp == ARP_RANDOM ? 2 : 1, total = n * oct, i = s->idx++ % total;
    if (p->arp == ARP_DOWN) i = total - 1 - i;
    if (p->arp == ARP_UPDOWN && total > 1) { i = (s->idx - 1) % (2 * total - 2); if (i >= total) i = 2 * total - 2 - i; }
    if (p->arp == ARP_RANDOM) i = next(&s->rnd) % total;
    play(s, keys[i % n] + 12 * (i / n), step % 4 ? 88 : 110);
}
void perf_tick(Synth *s) {
    sync(s); Params *p = &s->p; int arp = s->cur_arp;
    double at = s->beat * 4; int step = (int)floor(at);
    if (arp && s->nkeys) {
        if (step != s->step) arp_step(s, step);
        else if (at - step > .6) {
            if (arp != ARP_ACID) quiet(s);
            else { Pattern x = p->pattern >= PATTERNS - 1 ? random_line(p->seed) : lines[p->pattern < 0 ? 0 : p->pattern]; int len = p->steps < 1 || p->steps > 16 ? 16 : p->steps;
                if (!(x.sld >> (step % len) & 1)) synth_acid_off(s); }
        }
    }
    s->step = step; s->beat += (double)BLOCK / SR * p->bpm / 60;
}
