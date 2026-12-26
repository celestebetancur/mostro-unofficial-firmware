/* Engine checks, CPU benchmark and a WAV demo. Needs no sound card. */
#include "synth.h"
#include "looper.h"
#include "midi.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static Synth s; static int fails;
static void check(const char *n, int ok, double v) { printf("%s %-34s %.4f\n", ok ? "PASS" : "FAIL", n, v); fails += !ok; }
static float R[BLOCK];
static void mono(Synth *x, float *o) { perf_tick(x); synth_render(x, o, R); }
static const char *en[ENGINES] = { "FM","Trance","Acid","Hoover","Reese","Sync","String","Organ","Choir","Fold","Noise","Drum","Granular","Wavetable" };
static void setup(int e) {              /* a plain, open, dry sound */
    synth_init(&s, 4); s.p.engine = e; s.p.cut = 1; s.p.shape = .15f; s.p.reso = 0; s.p.sub = 0; s.p.index = 1; s.p.feedback = 0; s.p.ratio = 1; s.p.echo = 0; s.p.lfo_amount = 0;
    s.p.attack = .002f; s.p.decay = .3f; s.p.env_amount = 0; s.p.volume = .5f; s.p.flags = ENV_AMP | SUSTAIN; s.p.level = 1;
}
static double cpu_now(void) { struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(int argc, char **argv) {         /* no argument: everything. cpu: only the benchmark. check: only the checks */
    const char *only = argc > 1 ? argv[1] : "";
    float b[BLOCK]; static float a[SR]; if (!strcmp(only, "cpu")) goto cpu;
    synth_init(&s, 1); s.p.index = s.p.feedback = s.p.sub = 0; synth_note_on(&s, 69, 100);
    for (int i = 0; i + BLOCK <= SR; i += BLOCK) mono(&s, a + i);
    int z = 0, first = -1, last = 0;
    for (int i = SR / 4; i < SR; i++) if (a[i-1] < 0 && a[i] >= 0) { if (first < 0) first = i; else z++; last = i; }
    double hz = (double)z * SR / (last - first); check("A4 frequency in Hz", fabs(hz - 440) < 0.5, hz);
    double c = 0, d = 0, e = 0;         /* residue after removing the 440 Hz partial */
    for (int i = SR / 2; i < SR; i++) { double w = 2 * M_PI * 440 * i / SR; c += a[i] * cos(w); d += a[i] * sin(w); e += a[i] * a[i]; }
    double fund = 2 * (c * c + d * d) / (SR / 2), res = 10 * log10(fabs(e - fund) / e + 1e-12);
    check("sine residue in dB", res < -45, res);
    synth_note_off(&s, 69); for (int i = 0; i < 3 * SR / BLOCK; i++) mono(&s, b);
    float pk = 0; for (int i = 0; i < BLOCK; i++) pk = fmaxf(pk, fabsf(b[i])); check("silent after release", pk < 1e-4 && s.v[0].note < 0, pk);

    synth_init(&s, 4); s.p.ratio = 7; s.p.index = 8; s.p.feedback = 1; s.p.sub = 1; s.p.volume = 1; s.p.lfo_amount = 1; s.p.flags = 511; s.p.echo = 1; s.p.echo_time = 0.1f;
    pk = 0; int bad = 0;
    for (int i = 0; i < 4 * SR / BLOCK; i++) {
        if (i % 40 == 0) synth_note_on(&s, 24 + (i / 40 * 7) % 96, 127);
        if (i % 40 == 30) synth_note_off(&s, 24 + (i / 40 * 7) % 96);
        mono(&s, b); for (int n = 0; n < BLOCK; n++) { bad += !(b[n] >= -1.001f && b[n] <= 1.001f); pk = fmaxf(pk, fabsf(b[n])); }
    }
    check("extreme settings stay in range", !bad && pk > 0.1f, pk);

    synth_init(&s, 1); s.p.flags = MONO | SUSTAIN; s.p.glide = 0.3f;
    synth_note_on(&s, 48, 100); mono(&s, b); synth_note_on(&s, 60, 100); mono(&s, b);
    float gl = s.v[0].pitch; for (int i = 0; i < SR / BLOCK; i++) mono(&s, b);
    check("mono glide starts low, arrives", gl < 49 && fabsf(s.v[0].pitch - 60) < 0.01f, s.v[0].pitch);
    synth_note_off(&s, 60); for (int i = 0; i < SR / BLOCK; i++) mono(&s, b);
    check("mono returns to held note", s.v[0].gate && fabsf(s.v[0].pitch - 48) < 0.01f, s.v[0].pitch);

    synth_init(&s, 1); s.p.echo = 0.6f; s.p.echo_time = 0.5f; s.p.decay = 0.02f; s.p.flags = ENV_AMP;
    for (int i = 0; i < SR / BLOCK; i++) mono(&s, b);
    synth_note_on(&s, 69, 127); float gap = 0, rep = 0;
    for (int i = 0; i < SR * 7 / 10; i += BLOCK) { if (i > SR / 20) synth_note_off(&s, 69); mono(&s, b);
        for (int n = 0; n < BLOCK; n++) { if (i > SR * 3 / 10 && i < SR * 48 / 100) gap = fmaxf(gap, fabsf(b[n])); if (i > SR / 2) rep = fmaxf(rep, fabsf(b[n])); } }
    check("echo repeats after 0.5 s", rep > 0.02f && gap < rep * 0.05f, rep);

    static Looper l; LoopEvent ev; int got = 0, okl = 1; memset(&l, 0, sizeof l);
    loop_press(&l); for (int t = 0; t < 100; t++) { if (t == 10) loop_add(&l, 60, 100); if (t == 40) loop_add(&l, 60, 0); loop_tick(&l); }
    loop_press(&l);
    for (int t = 0; t < 250; t++) { while (loop_next(&l, &ev)) { got++; okl &= ev.t == (unsigned)(t % 100) && (ev.t == 10 || ev.t == 40); } loop_tick(&l); }
    check("looper repeats on time", okl && got == 6, got);

    static const unsigned char in[] = { 0x90,60,0xf8,100, 62,90, 0xf0,1,2,3,0xf7, 5, 0xc2,7, 9, 0xe0,0,64, 0x80,60,0 };
    Midi mp = { .fd = -1 }; int nm = 0, okm = 1; static const int want[6][3] = { {0x90,60,100},{0x90,62,90},{0xc2,7,0},{0xc2,9,0},{0xe0,0,64},{0x80,60,0} };
    for (unsigned i = 0; i < sizeof in; i++) if (midi_parse(&mp, in[i])) { okm &= nm < 6 && mp.status == want[nm][0] && mp.data[0] == want[nm][1] && mp.data[1] == want[nm][2]; nm++; }
    check("MIDI parser, running status, SysEx", okm && nm == 6, nm);


    static float w[2 * SR]; char nm2[64];
    for (int e = 1; e < ENG_NOISE; e++) {       /* pitch of a held A3 by autocorrelation */
        setup(e); if (e == ENG_STRING) s.p.decay = 2;
        perf_on(&s, 57, 100); for (int i = 0; i + BLOCK <= SR; i += BLOCK) mono(&s, w + i);
        double best = 0, r0 = 0, bl = 0; double r[600];
        for (int l = 180; l < 600; l++) { double x = 0; for (int i = SR / 4; i < SR / 4 + 9600; i++) x += w[i] * w[i + l]; r[l] = x; }
        for (int i = SR / 4; i < SR / 4 + 9600; i++) r0 += w[i] * w[i];
        for (int l = 181; l < 599; l++) if (r[l] > best) best = r[l];
        for (int l = 181; l < 599; l++) if (r[l] > .93 * best && r[l] >= r[l-1] && r[l] >= r[l+1]) { bl = l + .5 * (r[l-1] - r[l+1]) / (r[l-1] - 2 * r[l] + r[l+1]); break; }
        double hz3 = bl ? SR / bl : 0, cents = fabs(1200 * log2(fmax(hz3, 1) / 220)), c2 = fabs(1200 * log2(fmax(hz3, 1) / 110));
        snprintf(nm2, sizeof nm2, "%s plays A3", en[e]); check(nm2, best > .4 * r0 && fmin(cents, e == ENG_ORGAN ? c2 : 9999) < 12, hz3);
    }
    for (int e = 0; e < ENGINES; e++) {         /* release to silence, then worst-case settings */
        setup(e); perf_on(&s, 60, 100); float hi = 0, q = 0;
        for (int i = 0; i < SR / 4 / BLOCK; i++) { mono(&s, b); for (int n = 0; n < BLOCK; n++) hi = fmaxf(hi, fabsf(b[n])); }
        perf_off(&s, 60); for (int i = 0; i < 4 * SR / BLOCK; i++) mono(&s, b);
        for (int n = 0; n < BLOCK; n++) q = fmaxf(q, fabsf(b[n]) + fabsf(R[n]));
        snprintf(nm2, sizeof nm2, "%s sounds, then goes silent", en[e]); check(nm2, hi > .02f && q < 1e-4, hi);
        int wrong = 0; float top = 0;
        for (int v = 0; v < 6; v++) {
            setup(e); Params *p = &s.p; p->reso = 1; p->drive = v & 1; p->noise = 1; p->sub = 1; p->echo = p->reverb = p->volume = p->lfo_amount = p->env_amount = p->accent = p->pump = 1;
            p->shape = v / 5.f; p->cut = v % 3 / 2.f; p->flags = v & 1 ? 511 : 511 | MONO; p->glide = .1f; p->lfo_hz = 25; p->attack = 0; p->decay = v & 2 ? 8 : .02f; p->arp = v; p->chord = v; p->gate = v; p->bpm = 200; p->saws = 7; p->echo_sync = .75f; p->penv = 1; p->level = 2.5f;
            for (int i = 0; i < SR / BLOCK; i++) {
                if (i % 30 == 0) perf_on(&s, 12 + (i / 30 * 11) % 108, 127);
                if (i % 30 == 25) perf_off(&s, 12 + (i / 30 * 11) % 108);
                if (i % 200 == 100) p->arp = (p->arp + 1) % ARPS;
                mono(&s, b); for (int n = 0; n < BLOCK; n++) { wrong += !(fabsf(b[n]) <= 1.001f && fabsf(R[n]) <= 1.001f); top = fmaxf(top, fabsf(b[n])); }
            }
        }
        snprintf(nm2, sizeof nm2, "%s survives extremes", en[e]); check(nm2, !wrong && top > .05f, wrong);
    }
    {   /* filter: level of the 4th harmonic, closed against open, compared with four one-pole stages */
        double z[2], f = 130.8128 * 4, fc = 25 * pow(2, .35 * 9.6 - .4), fo = 25 * pow(2, 9.6 - .4);
        for (int k = 0; k < 2; k++) { setup(ENG_ACID); s.p.shape = 0; s.p.cut = k ? 1 : .35f; perf_on(&s, 48, 100); double x = 0, y = 0;
            for (int i = 0; i + BLOCK <= SR; i += BLOCK) { mono(&s, b); if (i >= SR / 2) for (int n = 0; n < BLOCK; n++) { double q = 2 * M_PI * f * (i + n) / SR; x += b[n] * cos(q); y += b[n] * sin(q); } } z[k] = 10 * log10(x * x + y * y); }
        double err = z[0] - z[1] + 40 * log10((1 + f * f / fc / fc) / (1 + f * f / fo / fo)); check("filter slope, dB from theory", fabs(err) < 2, err);
    }
    {   /* arpeggio order and timing at 120 BPM: a step every 125 ms */
        setup(ENG_TRANCE); s.p.arp = ARP_UP; s.p.bpm = 120; perf_on(&s, 60, 100); perf_on(&s, 64, 100); perf_on(&s, 67, 100);
        static const int up[4] = { 60, 64, 67, 60 }; int seen = 0, ok = 1, lastn = -1; double at = 0;
        for (int i = 0; i < SR / 2 / BLOCK; i++) { mono(&s, b); int n = s.nsound ? s.sounding[0] : -1; if (n != lastn && n >= 0) { ok &= seen < 4 && n == up[seen] && fabs(i * (double)BLOCK / SR - seen * .125) < .003; seen++; at = i * (double)BLOCK / SR; } lastn = n; }
        check("arpeggio order and timing", ok && seen == 4, at);
        perf_off(&s, 60); perf_off(&s, 64); perf_off(&s, 67); for (int i = 0; i < 40; i++) mono(&s, b);
        int g = 0; for (int i = 0; i < VAV; i++) g += s.v[i].gate; check("arpeggio stops with the keys", !g, g);
        s.p.latch = 1; perf_on(&s, 60, 100); perf_off(&s, 60); int on = 0; for (int i = 0; i < SR / BLOCK; i++) { mono(&s, b); on += s.nsound > 0; } check("latch keeps it going", on > 300, on);
        s.p.arp = 0; for (int i = 0; i < 40; i++) mono(&s, b); g = 0; for (int i = 0; i < VAV; i++) g += s.v[i].gate; check("arp off releases everything", !g, g);
        setup(ENG_TRANCE); s.p.chord = 1; perf_on(&s, 60, 100); mono(&s, b); g = 0; for (int i = 0; i < VAV; i++) g += s.v[i].gate; perf_off(&s, 60); mono(&s, b); for (int i = 0; i < VAV; i++) g += 100 * s.v[i].gate; check("chord presses and releases 4", g == 4, g);
    }
    {   /* acid: 16 steps, slides tie, accents louder, drums play all 12 */
        setup(ENG_ACID); s.p.arp = ARP_ACID; s.p.pattern = 0; s.p.bpm = 120; s.p.accent = 1; perf_on(&s, 36, 100); int notes = 0, ties = 0, acc = 0, was = -1;
        for (int i = 0; i < 2 * SR / BLOCK; i++) { mono(&s, b); if (s.step != was) { was = s.step; notes += s.v[0].gate; ties += s.v[0].slide; acc += s.v[0].acc > 0; } }
        check("acid line plays 16 steps", notes == 16, notes); check("acid line slides", ties >= 2, ties); check("acid line accents", acc == 4, acc);
        int good = 0; for (int k = 0; k < 12; k++) { setup(ENG_DRUM); s.p.shape = .4f; s.p.decay = .4f; for (int i = 0; i < 100; i++) mono(&s, b); perf_on(&s, 60 + k, 110); float hi = 0; for (int i = 0; i < SR / 4 / BLOCK; i++) { mono(&s, b); for (int n = 0; n < BLOCK; n++) hi = fmaxf(hi, fabsf(b[n])); } good += hi > .03f; } check("twelve drums sound", good == 12, good);
    }
    {   /* synced delay: 3/4 beat at 120 BPM is 375 ms, on the left first */
        setup(ENG_TRANCE); s.p.echo = .7f; s.p.echo_sync = .75f; s.p.bpm = 120; s.p.decay = .02f; for (int i = 0; i < SR / BLOCK; i++) mono(&s, b);
        perf_on(&s, 69, 127); double when = 0; float gapx = 0; for (int i = 0; i < SR / 2 / BLOCK; i++) { if (i == 30) perf_off(&s, 69); mono(&s, b); double t = i * (double)BLOCK / SR; float m = 0; for (int n = 0; n < BLOCK; n++) m = fmaxf(m, fabsf(b[n])); if (t > .2 && t < .36) gapx = fmaxf(gapx, m); if (t > .36 && m > .01f && !when) when = t; }
        check("synced delay arrives at 375 ms", fabs(when - .375) < .004 && gapx < .005f, when);
    }
    {   /* layers: both engines follow the same notes, an octave apart, and stop together */
        extern int second_gates(int *note); int nt = 0;
        setup(ENG_TRANCE); s.layer = (Layer){ 1, -1, .5f, s.p }; s.layer.p.engine = ENG_REESE; perf_on(&s, 60, 100); mono(&s, b); int g = second_gates(&nt); check("layer plays an octave below", g == 1 && nt == 48 && voices(&s) == 8, nt);
        perf_off(&s, 60); mono(&s, b); check("layer releases with the key", !second_gates(&nt), g);
        s.p.arp = ARP_ACID; s.p.pattern = 0; perf_on(&s, 48, 100); mono(&s, b); g = second_gates(&nt); check("layer follows an acid line", g == 1 && nt == 36, nt);
        perf_off(&s, 48); for (int i = 0; i < 40; i++) mono(&s, b); check("layer stops with the line", !second_gates(&nt), 0);
        s.p.arp = 0; perf_on(&s, 60, 100); mono(&s, b); s.layer.on = 0; mono(&s, b); check("layer off: 12 voices again", voices(&s) == VAV, voices(&s));
    }
cpu:
    for (int e = 0; e < ENGINES && strcmp(only, "check"); e++) {         /* full load: every voice and every effect */
        setup(e); s.p.flags = 255 | SUSTAIN; s.p.saws = 7; s.p.shape = .7f; s.p.lfo_amount = .5f; s.p.echo = .5f; s.p.reverb = .5f; s.p.pump = .5f; s.p.drive = .5f; s.p.sub = .7f; s.p.noise = .2f; s.p.gate = 3; s.p.decay = 5; s.p.cut = .6f; s.p.reso = .5f; mono(&s, b);
        for (int i = 0; i < voices(&s); i++) synth_note_on(&s, 36 + i * 2, 100);
        double worst = 0, t0 = cpu_now(); int n = 2 * SR / BLOCK;
        for (int i = 0; i < n; i++) { double t = cpu_now(); mono(&s, b); t = cpu_now() - t; if (t > worst) worst = t; }
        printf("CPU  %-7s %2d voices %5.1f%%, worst block %4.0f of %.0f us\n", en[e], voices(&s), (cpu_now() - t0) / 2 * 100, worst * 1e6, 1e6 * BLOCK / SR);
    }
    static const int pair[][2] = { { ENG_CHOIR, ENG_WAVE }, { ENG_TRANCE, ENG_CHOIR }, { ENG_TRANCE, ENG_WAVE }, { ENG_HOOVER, ENG_TRANCE }, { ENG_GRAIN, ENG_WAVE }, { ENG_ORGAN, ENG_CHOIR }, { ENG_ACID, ENG_REESE } };
    for (unsigned e = 0; e < sizeof pair / sizeof pair[0] && strcmp(only, "check"); e++) {     /* two engines, all voices, every effect */
        setup(pair[e][0]); s.p.flags = 255 | SUSTAIN; s.p.saws = 7; s.p.shape = .7f; s.p.lfo_amount = .5f; s.p.sub = .7f; s.p.noise = .2f; s.p.decay = 5; s.p.cut = .6f; s.p.reso = .5f; s.p.accent = 1; s.p.dens = 1;
        s.layer = (Layer){ 1, 0, .5f, s.p }; s.layer.p.engine = pair[e][1]; s.p.echo = s.p.reverb = s.p.pump = s.p.drive = .5f; s.p.gate = 3; mono(&s, b);
        for (int i = 0; i < voices(&s); i++) synth_note_on(&s, 36 + i * 2, 100);
        double worst = 0, t0 = cpu_now(); int n = 2 * SR / BLOCK; for (int i = 0; i < n; i++) { double t = cpu_now(); mono(&s, b); t = cpu_now() - t; if (t > worst) worst = t; }
        printf("CPU  %-9s + %-9s %2d voices each %5.1f%%, worst block %4.0f of %.0f us\n", en[pair[e][0]], en[pair[e][1]], voices(&s), (cpu_now() - t0) / 2 * 100, worst * 1e6, 1e6 * BLOCK / SR);
    }
    printf("%d failed\n", fails); return fails != 0;
}
