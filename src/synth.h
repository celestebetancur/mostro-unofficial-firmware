/* MOSTRO sound engines. Four voices are computed per vector. */
#ifndef SYNTH_H
#define SYNTH_H
#include <math.h>
#include <stdint.h>
#define SR 48000
#define BLOCK 32                /* control period in samples */
#define ECHO_LEN 131072         /* samples, power of two */
#define VAG 3                   /* voice groups for the other engines */
#define VAV (VAG * 4)
#define MAX_GROUPS 8            /* 4 voices each */
typedef float   vf __attribute__((vector_size(16)));
typedef int32_t vi __attribute__((vector_size(16)));

enum { ENV_INDEX = 1, ENV_RATIO = 2, ENV_FEEDBACK = 4, ENV_AMP = 8,
       LFO_PITCH = 16, LFO_FEEDBACK = 32, LFO_RATIO = 64, LFO_INDEX = 128,
       SUSTAIN = 256, MONO = 512, LFO_SYNC = 1024 };

typedef struct {
    float ratio, index, feedback;       /* modulator:carrier, 0..8, 0..1 */
    float attack, decay, env_amount;    /* seconds, seconds, 0..1 */
    float lfo_hz, lfo_amount;           /* 0..1 */
    float sub, volume;                  /* 0..1 */
    float glide;                        /* seconds, mono only */
    float echo, echo_time;              /* 0..1, seconds up to 1.9 */
    unsigned flags;
    float level;                        /* preset loudness trim. Saved versions 1 and 2 end here */
    int engine;                         /* ENG_FM keeps old presets working */
    float cut, shape, reso, drive, noise, release, penv;    /* release 0: follows decay */
    int saws; float bpm, echo_sync, reverb, pump, accent;    /* echo_sync in beats, 0: echo_time */
    int arp, pattern, gate, chord, latch, steps; unsigned seed;     /* saved version 3 ends here */
    int table; float spray, dens;       /* Granular: sound, scatter, overlap. Wavetable: table. Both: accent is octave jumps or detune */
} Params;
/* A second engine under the first, for the layered bank. Rhythm and effects come from the main sound. */
typedef struct { int on, octave; float mix; Params p; } Layer;     /* mix 0..1: main..second, .5 is both */
#define LAYER_VOICES 8          /* per engine, so two of them cost little more than one alone */
enum { ENG_FM, ENG_TRANCE, ENG_ACID, ENG_HOOVER, ENG_REESE, ENG_SYNC, ENG_STRING, ENG_ORGAN, ENG_CHOIR, ENG_FOLD, ENG_NOISE, ENG_DRUM, ENG_GRAIN, ENG_WAVE, ENGINES };
enum { ARP_OFF, ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_RANDOM, ARP_WIDE, ARP_ROLL, ARP_ACID, ARPS };
#define PATTERNS 9              /* the last is random */
#define GATES 8
#define CHORDS 10               /* the last two follow the scale: triad and seventh */
#define CHORD_SCALE 8

typedef struct { float level, vel, pitch, fenv, acc, t; int fstage, slide, fresh; int note, gate, stage; uint32_t age; } Voice;
typedef struct { vi pc, pm, ps; vf fb1, fb2, index, fb, amp; } Group;
typedef struct { vi ph[8]; vf s[2][4], sv[2][3][2], hp; vf G, K, D, amp, dg, f1, f2, tone, nz; } VGroup;
#define GRAINS 6                /* per voice */
typedef struct { uint32_t pos, inc; float w, dw, gl, gr; } Grain;
typedef struct {
    Params p; Layer layer; volatile float bend, mod;  /* semitones, vibrato 0..1 */
    float cv[3];                        /* rear jacks: added to the indice, relacion and feedback knobs, -.5 (0 V) to .5 (5 V). Never saved */
    int limit; float mix_a, mix_b;       /* voices when layered, else 0 */
    int groups; uint32_t clock; float lfo;
    Voice v[MAX_GROUPS * 4]; Group g[MAX_GROUPS];
    int held[16], nheld;                /* mono note stack */
    float gain, echo_fb;                /* echo_fb 0: repeats follow the echo amount */
    VGroup va[VAG]; volatile int key; int cur_key;       /* root << 12 | seven-note scale, for the chords that follow it */
    int cur_engine, cur_chord, cur_arp; vi rng; unsigned rnd;
    vf ks[VAG][2048], ks_lp[VAG]; unsigned ks_pos; int ks_burst[VAV];
    Grain gr[VAV][GRAINS]; float gnext[VAV], wpos[VAG]; uint32_t wph[VAV][4];
    /* performance: held keys, arpeggiator, clock */
    int keys[16], nkeys, phys, step, idx, sounding[8], nsound, clocked; double beat;
    /* effects */
    float echo[2][ECHO_LEN], rev[8][4096], ap[2][512], rev_x[8], echo_x[2]; unsigned pos; int echo_at; float echo_fade, echo_mix, gate_g, pump_g, drv;
} Synth;

void synth_init(Synth *s, int groups);
void synth_note_on(Synth *s, int note, int velocity);
void synth_note_off(Synth *s, int note);
void synth_all_off(Synth *s);
void synth_switch(Synth *s);                             /* apply an engine change */
void synth_acid(Synth *s, int voice, int note, int accent, int slide, float level);
void synth_acid_off(Synth *s);
void synth_render(Synth *s, float *L, float *R);        /* BLOCK samples, -1..1 */
void va_render(Synth *s, float *L, float *R);
int tables_load(void); void capture(const float *L, const float *R);
void grains(Synth *s, int gi, vf hz, float pos, float size, vf *L, vf *R);
void waves(Synth *s, int gi, vf hz, float pos, vf *L, vf *R);
void fx_render(Synth *s, float *L, float *R);
#define ECHO_FB_MAX .93f         /* below 1, so the repeats always die away */
/* The knob is the middle: 5 V reaches the top of the range from anywhere, 0 V a quarter of the knob, since a closed filter would be silence. */
static inline float with_cv(float knob, float cv) { return cv >= 0 ? fminf(1, knob + fmaxf(0, 1 - knob) * 2 * cv) : knob * (1 + 1.5f * fmaxf(-.5f, cv)); }
static inline float echo_repeats(const Synth *s) { return s->echo_fb > 0 ? s->echo_fb : .25f + .55f * s->p.echo; }
void perf_on(Synth *s, int note, int velocity);         /* keys and MIDI: chords, arp, latch */
void perf_off(Synth *s, int note);
void perf_panic(Synth *s);
void perf_tick(Synth *s);                               /* once per block, before synth_render */
static inline int voices(const Synth *s) { int n = s->p.engine == ENG_FM ? s->groups * 4 : VAV; return s->limit && s->limit < n ? s->limit : n; }
#endif
