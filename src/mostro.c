/* MOSTRO firmware: panel, keyboard, looper, presets and audio output. */
#define _GNU_SOURCE
#include "synth.h"
#include "looper.h"
#include "audio.h"
#include "master.h"
#include "panel.h"
#include "presets.h"
#include "savekeys.h"
#include "midi.h"
#include <fcntl.h>
#include <linux/gpio.h>
#include <linux/i2c-dev.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include "cvnote.h"
#include <linux/i2c.h>

static volatile sig_atomic_t stop; static void on_stop(int s) { (void)s; stop = 1; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

/* ---- shared between the panel and audio threads ---- */
enum { EV_NOTE, EV_LOOP, EV_PANIC };
typedef struct { int type, note, vel; } Event;
static Event ring[256]; static _Atomic unsigned head, tail;
static void post(Event e) { unsigned h = head; if (h - tail < 256) { ring[h % 256] = e; head = h + 1; } }
static Synth synth; static Looper looper;       /* audio thread owns these, except synth.p */
static volatile int dropouts; static float apart[KNOBS];    /* how far the second layer's knobs sit from the main ones */

/* ---- hardware ---- */
static int gpio_out(Pin p, int value) {
    char path[32]; snprintf(path, sizeof path, "/dev/gpiochip%d", p.chip);
    int fd = open(path, O_RDWR | O_CLOEXEC); if (fd < 0) { perror(path); exit(1); }
    struct gpiohandle_request r = { .lines = 1, .flags = GPIOHANDLE_REQUEST_OUTPUT };
    r.lineoffsets[0] = p.line; r.default_values[0] = value; strcpy(r.consumer_label, "mostro");
    if (ioctl(fd, GPIO_GET_LINEHANDLE_IOCTL, &r) < 0) { fprintf(stderr, "gpio %d_%d: ", p.chip, p.line); perror(""); exit(1); }
    close(fd); return r.fd;
}
/* All buttons on one chip are read with a single call. */
static struct { int fd, n, id[32]; } bank[4];
static void open_buttons(void) {
    for (int c = 0; c < 4; c++) {
        struct gpiohandle_request r = { .flags = GPIOHANDLE_REQUEST_INPUT }; strcpy(r.consumer_label, "mostro");
        for (int i = 0; i < BUTTONS; i++) if (button_pin[i].chip == c) { bank[c].id[r.lines] = i; r.lineoffsets[r.lines++] = button_pin[i].line; }
        bank[c].n = r.lines; if (!r.lines) continue;
        char path[32]; snprintf(path, sizeof path, "/dev/gpiochip%d", c);
        int fd = open(path, O_RDWR | O_CLOEXEC);
        if (fd < 0 || ioctl(fd, GPIO_GET_LINEHANDLE_IOCTL, &r) < 0) { perror("buttons"); exit(1); }
        close(fd); bank[c].fd = r.fd;
    }
}
static void read_buttons(int *pressed) {        /* keeps the last state if a read fails */
    for (int c = 0; c < 4; c++) {
        struct gpiohandle_data d = { 0 };
        if (bank[c].n && ioctl(bank[c].fd, GPIOHANDLE_GET_LINE_VALUES_IOCTL, &d) == 0)
            for (int k = 0; k < bank[c].n; k++) pressed[bank[c].id[k]] = !d.values[k];
    }
}
static void put(int h, int v) { struct gpiohandle_data d = { .values = { v } }; ioctl(h, GPIOHANDLE_SET_LINE_VALUES_IOCTL, &d); }
static int adc(int ch) {
    char b[96]; snprintf(b, sizeof b, "/sys/bus/iio/devices/iio:device0/in_voltage%d_raw", ch);
    int fd = open(b, O_RDONLY | O_CLOEXEC); if (fd < 0) return -1;
    long n = read(fd, b, 15); close(fd); if (n <= 0) return -1;
    b[n] = 0; return atoi(b);
}
static volatile float cv_in[3];
static struct { int on, note; float gate, pitch, mod[3]; } cv_show = { .note = -1 };     /* volts for the web page, below -50: empty jack (-ffast-math has no NAN). Panel thread only */
/* Without its supply the circuit leaves all three inputs together somewhere from 1350 to 2080: ignore the jacks then. */
static int cv_powered(const int *raw) {
    int lo = raw[0], hi = raw[0]; for (int i = 1; i < 3; i++) { if (raw[i] < lo) lo = raw[i]; if (raw[i] > hi) hi = raw[i]; }
    return hi > 2080 || hi - lo > 250;
}
static float cv_level(int raw) {
    float d = CV_MID - raw; d = d > CV_DEAD ? d - CV_DEAD : d < -CV_DEAD ? d + CV_DEAD : 0;
    return fmaxf(-.5f, fminf(.5f, d / CV_SPAN));
}
/* An empty jack must do nothing, and only its perfect stillness at one level tells it from a voltage. */
static float cv_jack(int i, int raw, double t) {
    static double since[3]; if (abs(raw - CV_EMPTY) > CV_STILL) since[i] = t;
    return t - since[i] > .4 ? 0 : cv_level(raw);
}
static void cv_smooth(void) {                    /* about 8 ms, hides the steps between readings */
    for (int i = 0; i < 3; i++) { float x = synth.cv[i] + (cv_in[i] - synth.cv[i]) * .08f; synth.cv[i] = cv_in[i] == 0 && fabsf(x) < .0005f ? 0 : x; }
}
static int led[LEDS], led_was[LEDS], led_invert, i2c = -1, seg_was[2] = { -1, -1 };
static void set_led(int i, int on) { on = !!on; if (on != led_was[i]) { led_was[i] = on; put(led[i], on ^ led_invert); } }
static void segments(int d, int v) {            /* d 0: left digit, 1: right. v bit 0 is segment a */
    int out = 0; for (int i = 0; i < 8; i++) if (v >> i & 1) out |= 1 << seg_bit[d][i];
    unsigned char b[2] = { 0x12 + d, out };
    if (i2c >= 0 && v != seg_was[d] && write(i2c, b, 2) == 2) seg_was[d] = v;
}
static void number(int n, int dots) {       /* dots 1: right, 2: both, 3: left. They tell the bank */
    static const unsigned char f[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
    int a = abs(n); segments(0, (n < 0 ? 0x40 : f[a / 10 % 10]) | (dots > 1 ? 0x80 : 0)); segments(1, f[a % 10] | (dots == 1 || dots == 2 ? 0x80 : 0));
}

static void layer_apart(void);
static const unsigned short scales[12] = {      /* bit n: semitone n */
    0xfff, 0xab5, 0x5ad, 0x6ad, 0x5ab, 0xad5, 0x6b5, 0x56b, 0x9ad, 0x295, 0x4a9, 0x4e9 };
/* ---- presets ---- */
/* Slots 0 to 199 and 300 to 399 (layers) are built in and never written. 200 to 299 belong to the user, in presets/NNN.bin. */
enum { USER = 200, LAYERS = 300, SLOTS = 400 };
static int own(int s) { return s >= USER && s < LAYERS; }
typedef struct { unsigned char magic[4]; int version, root, scale, octave; Params p; char name[24]; Layer layer; float echo_fb; } Preset;
static int root, scale, octave, slot, mine; static char sound[24] = "";      /* mine: a saved user sound is loaded */
/* Chords that follow the scale need seven notes: chromatic and major pentatonic use major, minor pentatonic and blues use minor. */
static void set_key(void) { static const unsigned char seven[12] = { 1, 1, 2, 3, 4, 5, 6, 7, 8, 1, 2, 2 }; synth.key = root << 12 | scales[seven[scale]]; }
static void preset_path(char *b, size_t n) { snprintf(b, n, "presets/%03d.bin", slot); }
static int free_slot(void) { char b[32]; for (int i = USER; i < LAYERS; i++) { snprintf(b, sizeof b, "presets/%03d.bin", i); if (access(b, F_OK)) return i; } return -1; }
static int write_preset(void) {
    char path[32], tmp[40]; preset_path(path, sizeof path); snprintf(tmp, sizeof tmp, "%s.tmp", path);
    Preset x; memset(&x, 0, sizeof x); memcpy(x.magic, "MSTR", 4); x.version = 6; x.root = root; x.scale = scale; x.octave = octave; x.p = synth.p; x.layer = synth.layer; x.echo_fb = synth.echo_fb; memcpy(x.name, sound, sizeof x.name);
    FILE *f = fopen(tmp, "wb"); if (!f) return 0;
    int ok = fwrite(&x, sizeof x, 1, f) == 1 && fflush(f) == 0 && fsync(fileno(f)) == 0; ok &= fclose(f) == 0;
    if (!ok || rename(tmp, path)) return 0;
    int d = open("presets", O_RDONLY | O_DIRECTORY | O_CLOEXEC);        /* the new name must survive a power cut too */
    if (d >= 0) { ok = fsync(d) == 0; close(d); }
    Preset y; f = fopen(path, "rb"); if (!f) return 0;                  /* say "saved" only for what reads back the same */
    ok &= fread(&y, 1, sizeof y, f) == sizeof y && !memcmp(&x, &y, sizeof x); fclose(f);
    return ok;
}
/* A user slot is saved over. From a built-in sound, the first free user slot is taken, and it becomes the current one. */
static int save_preset(void) {
    const int was = slot; if (!own(slot)) slot = free_slot();
    if (slot < 0 || !write_preset()) { slot = was; return 0; }
    mine = 1; return 1;
}
static const char *read_preset(void) {         /* user sound or built-in, else NULL */
    static char name[24]; char path[32]; preset_path(path, sizeof path); Preset x; memset(&x, 0, sizeof x); FILE *f = own(slot) ? fopen(path, "rb") : NULL; mine = 0;
    const char *what = NULL;
    if (f) {
        size_t n = fread(&x, 1, sizeof x, f); fclose(f);
        /* versions 1 and 2 are FM sounds with a shorter Params */
        size_t v1 = offsetof(Preset, p) + offsetof(Params, level), v2 = offsetof(Preset, p) + offsetof(Params, engine), v3 = offsetof(Preset, p) + offsetof(Params, table), v4 = offsetof(Preset, layer), v5 = offsetof(Preset, echo_fb);
        if ((x.version == 1 && n == v1) || (x.version == 2 && n == v2)) {
            if (x.version == 1) x.p.level = 1;
            x.p.engine = ENG_FM; x.p.bpm = 138; x.p.steps = 16; x.version = 3; n = v3;
        }
        if (x.version == 3 && n == v3) { x.p.table = 0; x.p.spray = .3f; x.p.dens = .5f; strcpy(x.name, "saved sound"); x.version = 4; n = v4; }
        if (x.version == 4 && n == v4) { memset(&x.layer, 0, sizeof x.layer); x.version = 5; n = v5; }      /* before layers */
        if (x.version == 5 && n == v5) { x.echo_fb = 0; x.version = 6; n = sizeof x; }      /* before tap + eco */
        x.p.saws = x.p.saws < 1 ? 1 : x.p.saws > 7 ? 7 : x.p.saws;
        if (n == sizeof x && !memcmp(x.magic, "MSTR", 4) && x.version == 6 && x.echo_fb >= 0 && x.echo_fb <= 1 && x.layer.p.engine >= 0 && x.layer.p.engine < ENGINES && abs(x.layer.octave) <= 4 && x.p.engine >= 0 && x.p.engine < ENGINES && x.root >= 0 && x.root < 12 &&
            x.scale >= 0 && x.scale < 12 && abs(x.octave) <= 3) { memcpy(name, x.name, sizeof name); name[23] = 0; for (char *c = name; *c; c++) if (*c < 32 || *c == '"' || *c == '\\') *c = '-'; what = name; mine = 1; }
    }
    if (slot < USER && slot < FACTORY) {
        x.p = factory[slot].p; x.p.level = factory_level[slot]; x.octave = factory[slot].octave + 1;
        x.root = root; x.scale = scale; what = factory[slot].name;
    }
    if (slot >= LAYERS && slot - LAYERS < LAYERED) {
        const Layered *y = &layered[slot - LAYERS]; x.p = y->p; x.p.level = layered_level[slot - LAYERS]; x.octave = y->octave + 1;
        x.layer = (Layer){ 1, y->under, y->mix, y->q }; x.layer.p.level = layer_trim[slot - LAYERS]; x.root = root; x.scale = scale; what = y->name;
    }
    if (!what) return NULL;
    x.p.volume = synth.p.volume;                /* the volume knob always rules */
    synth.layer = x.layer; synth.p = x.p; synth.echo_fb = x.echo_fb; layer_apart(); root = x.root; scale = x.scale; octave = x.octave; set_key(); return what;
}
static const char *load_preset(void) { const char *w = read_preset(); if (w) snprintf(sound, sizeof sound, "%s", w); return w; }     /* an empty slot keeps the sound and its name */
static int empty_slot(void) { return own(slot) && !mine; }

/* ---- MIDI: receives on every channel, sends on channel 1 ---- */
static Midi port[2] = { { .fd = -1 }, { .fd = -1 } };   /* 0 serial, 1 USB */
static const char *port_name[2] = { "serial", "USB" };
static unsigned long midi_in_count;
static const unsigned char knob_cc[KNOBS] = { 7, 74, 16, 3, 9, 78, 72, 77, 76, 91, 5 };
static void midi_send(int status, int a, int b) {
    unsigned char m[3] = { status, a, b }; int n = (status & 0xe0) == 0xc0 ? 2 : 3;
    for (int i = 0; i < 2; i++) if (port[i].fd >= 0 && write(port[i].fd, m, n) < 0 && errno != EAGAIN) { close(port[i].fd); port[i].fd = -1; }
}

/* ---- panel behaviour ---- */
static int key_note(int key) {                  /* keys step through the chosen scale */
    if (synth.p.engine == ENG_DRUM) return 60 + key;     /* one drum per key, whatever the scale */
    int n = -1, k = -1;
    while (k < key) { n++; if (scales[scale] >> (n % 12) & 1) k++; }
    return 48 + root + n + 12 * octave;
}
static void knob_to(Params *p, int k, float x) {
    if (p->engine != ENG_FM) switch (k) {       /* the other engines; the rest is shared */
    case K_INDICE: p->cut = x; return;
    case K_RELACION: p->shape = x; return;
    case K_FEEDBACK: p->reso = x; return;
    case K_ATAQUE: if (p->engine == ENG_ACID) { p->accent = x; return; } break;
    case K_RELAJACION: p->release = p->engine == ENG_ACID ? .05f : 0; break;    /* 0: release follows decay */
    case K_GLISS: if (p->engine == ENG_ACID) { p->glide = 0.02f + x * 0.4f; return; } break;
    }
    switch (k) {
    case K_VOLUMEN: p->volume = x * x; break;
    case K_INDICE: p->index = 10 * x * x; break;
    case K_RELACION: { float r = 0.5f + 4.5f * x, n = roundf(r * 2) / 2; p->ratio = fabsf(r - n) < 0.05f ? n : r; break; }
    case K_FEEDBACK: p->feedback = x; break;
    case K_ENV_CANTIDAD: p->env_amount = x; break;
    case K_ATAQUE: p->attack = 0.002f * powf(2000, x); break;
    case K_RELAJACION: p->decay = 0.02f * powf(400, x); break;
    case K_LFO_CANTIDAD: {                      /* centre 0, right runs free, left restarts on each note */
        float c = 2 * x - 1; p->lfo_amount = fabsf(c) < 0.05f ? 0 : (fabsf(c) - 0.05f) / 0.95f;
        p->flags = c < 0 ? p->flags | LFO_SYNC : p->flags & ~LFO_SYNC; break; }
    case K_FRECUENCIA: p->lfo_hz = 0.05f * powf(500, x); break;
    case K_ECO: p->echo = x; break;
    case K_GLISS:                               /* fully left is polyphonic, then mono with glide */
        p->glide = x < 0.04f ? 0 : (x - 0.04f) * 1.2f;
        p->flags = x < 0.04f ? p->flags & ~MONO : p->flags | MONO; break;
    }
}
static float knob_of(const Params *p, int k) {  /* where the knob would be for this sound: inverse of knob_to() */
    const int fm = p->engine == ENG_FM, acid = p->engine == ENG_ACID; float x = 0;
    switch (k) {
    case K_VOLUMEN: x = sqrtf(p->volume); break;
    case K_INDICE: x = fm ? sqrtf(p->index / 10) : p->cut; break;
    case K_RELACION: x = fm ? (p->ratio - 0.5f) / 4.5f : p->shape; break;
    case K_FEEDBACK: x = fm ? p->feedback : p->reso; break;
    case K_ENV_CANTIDAD: x = p->env_amount; break;
    case K_ATAQUE: x = acid ? p->accent : logf(fmaxf(p->attack, 0.002f) / 0.002f) / logf(2000); break;
    case K_RELAJACION: x = logf(fmaxf(p->decay, 0.02f) / 0.02f) / logf(400); break;
    case K_LFO_CANTIDAD: x = p->lfo_amount <= 0 ? 0.5f : 0.5f + (p->flags & LFO_SYNC ? -0.5f : 0.5f) * (0.05f + 0.95f * p->lfo_amount); break;
    case K_FRECUENCIA: x = logf(fmaxf(p->lfo_hz, 0.05f) / 0.05f) / logf(500); break;
    case K_ECO: x = p->echo; break;
    case K_GLISS: x = acid ? (p->glide - 0.02f) / 0.4f : p->flags & MONO ? 0.04f + p->glide / 1.2f : 0; break;
    }
    return fmaxf(0, fminf(1, x));
}
/* One knob moves both layers and keeps the distance between them. */
static void layer_apart(void) { for (int k = 0; k < KNOBS; k++) apart[k] = synth.layer.on ? knob_of(&synth.layer.p, k) - knob_of(&synth.p, k) : 0; }
static void knob(int k, float x) {
    Params *p = &synth.p, *q = &synth.layer.p; knob_to(p, k, x);
    if (!synth.layer.on || k == K_VOLUMEN || k == K_ECO) return;        /* shared */
    if (k == K_GLISS) { q->glide = p->glide; q->flags = (q->flags & ~MONO) | (p->flags & MONO); return; }
    if (k == K_ATAQUE && (p->engine == ENG_ACID) != (q->engine == ENG_ACID)) return;    /* accent on one side only */
    knob_to(q, k, fmaxf(0, fminf(1, x + apart[k])));
}
static void set_repeats(float x) { synth.echo_fb = fmaxf(.001f, x * ECHO_FB_MAX); }       /* 0 would mean automatic */
/* Buttons act on both layers too. */
static void set_flags(unsigned mask, unsigned value) {
    synth.p.flags = (synth.p.flags & ~mask) | (value & mask); if (synth.layer.on) synth.layer.p.flags = (synth.layer.p.flags & ~mask) | (value & mask);
}
static void set_sub(int on) { synth.p.sub = on ? 0.7f : 0; if (!on) synth.layer.p.sub = 0; }
static int sub_on(void) { return synth.p.sub > 0 || (synth.layer.on && synth.layer.p.sub > 0); }
/* tap + key. Returns the number to show. */
static int level_step(float *v) { int n = ((int)(*v * 4 + .5f) + 1) % 5; *v = n / 4.0f; return n; }
static int function(int key) {
    static const float beats[8] = { .25f, .5f, .75f, 1, 1.5f, 2, 1 / 3.0f, 2 / 3.0f };
    static const signed char lens[7] = { 16, 8, 12, 15, 7, 5, 3 };
    Params *p = &synth.p; const int acid = p->engine == ENG_ACID; int i;
    switch (key) {
    case 0: return p->chord = (p->chord + 1) % CHORDS;
    case 1:
        if (!acid) return p->arp = (p->arp + 1) % ARPS;
        if (p->arp != ARP_ACID) { p->pattern = 0; p->arp = ARP_ACID; return 1; }
        if (p->pattern + 1 >= PATTERNS) { p->arp = ARP_OFF; return 0; }
        return ++p->pattern + 1;
    case 2: return p->latch = !p->latch;
    case 3: return p->gate = (p->gate + 1) % GATES;
    case 4: return level_step(&p->pump);
    case 5: return level_step(&p->reverb);
    case 6: for (i = 0; i < 8 && fabsf(beats[i] - p->echo_sync) > .01f; i++) { }
        i = i > 6 ? 0 : i + 1; p->echo_sync = beats[i]; return i + 1;
    case 7: if (synth.layer.on) { i = (int)(synth.layer.mix * 10 + .5f); i = i >= 9 ? 1 : i + 1; synth.layer.mix = i / 10.0f; return i; }     /* balance, 5 is both */
        if (p->engine == ENG_GRAIN || p->engine == ENG_WAVE) return p->table = (p->table + 1) % (p->engine == ENG_GRAIN ? 9 : 8), p->table + 1;
        if (acid) { p->seed = p->seed % 99 + 1; p->pattern = PATTERNS - 1; p->arp = ARP_ACID; return p->seed; }
        return p->saws = p->saws >= 7 || p->saws < 1 ? 1 : p->saws + 2;
    case 8: return level_step(&p->drive);
    case 9: if (p->engine == ENG_GRAIN) return level_step(&p->spray);
        if (!acid) return level_step(&p->noise);
        for (i = 0; i < 7 && lens[i] != p->steps; i++) { }
        return p->steps = lens[i >= 6 ? 0 : i + 1];
    default: p->bpm = fmaxf(60, fminf(220, roundf(p->bpm) + (key == 10 ? -1 : 1))); return (int)p->bpm % 100;
    }
}
static void set_flag(unsigned flag, int on) { set_flags(flag, on ? flag : 0); }
/* A preset is a bank (controller 0, 0 to 3) and a program 0 to 99, the same numbers the display shows. */
static int midi_bank = -1;
static void send_slot(void) { midi_bank = slot / 100; midi_send(0xb0, 0, slot / 100); midi_send(0xc0, slot % 100, 0); }
/* The numbers of the makers' unfinished firmware, 101 to 119, also work. Its 120 was the scale, but stays "all sound off". */
static void original_cc(int a, float x) {
    static const signed char k[20] = { K_VOLUMEN, K_INDICE, K_RELACION, K_FEEDBACK, -1, -1, K_ENV_CANTIDAD, -1, K_ATAQUE, -1, K_RELAJACION, -1, -1, -1, K_ECO, -1, -1, K_GLISS, -1, -1 };
    static const unsigned env[5] = { 0, ENV_INDEX, ENV_RATIO, ENV_FEEDBACK, ENV_INDEX | ENV_RATIO | ENV_FEEDBACK };
    static const unsigned lfo[6] = { 0, LFO_INDEX, LFO_RATIO, LFO_FEEDBACK, LFO_PITCH, LFO_INDEX | LFO_RATIO | LFO_FEEDBACK | LFO_PITCH };
    if (k[a - 101] >= 0) { knob(k[a - 101], x); return; }
    switch (a) {
    case 105: set_sub(x >= .5f); break;
    case 106: set_flags(env[4], env[(int)(x * 4.99f)]); break;      /* none, each, all */
    case 108: set_flags(ENV_AMP, x >= .5f ? ENV_AMP : 0); break;
    case 110: set_flags(SUSTAIN, x >= .5f ? SUSTAIN : 0); break;
    case 112: synth.p.lfo_amount = x; if (synth.layer.on) synth.layer.p.lfo_amount = x; break;      /* its sync is separate */
    case 113: set_flags(LFO_SYNC, x >= .5f ? LFO_SYNC : 0); break;
    case 114: set_flags(lfo[5], lfo[(int)(x * 5.99f)]); break;
    case 116: set_repeats(x); break;
    case 117: synth.p.echo_sync = 0; synth.p.echo_time = .02f + 1.88f * x; break;
    case 119: octave = (int)(x * 6.99f) - 3; break;
    }
}
static void midi_message(const Midi *m) {
    static unsigned char held[128]; static int pedal; int a = m->data[0], b = m->data[1]; midi_in_count++;
    switch (m->status & 0xf0) {
    case 0x90: if (b) { held[a] = 0; post((Event){ EV_NOTE, a, b }); break; } /* fall through */
    case 0x80: if (pedal) held[a] = 1; else post((Event){ EV_NOTE, a, 0 }); break;
    case 0xe0: synth.bend = ((b << 7 | a) - 8192) / 4096.0f; break;
    case 0xc0: if (a < 100) { slot = (midi_bank >= 0 ? midi_bank : slot / 100) * 100 + a; load_preset(); } break;
    case 0xb0:
        for (int k = 0; k < KNOBS; k++) if (knob_cc[k] == a) knob(k, b / 127.0f);
        if (a == 0) midi_bank = b > 3 ? 3 : b;
        else if (a == 1) synth.mod = b / 127.0f;
        else if (a == 13) set_sub(b >= 64);
        else if (a == 14) set_flag(ENV_AMP, b >= 64);
        else if (a == 17) set_flag(SUSTAIN, b >= 64);
        else if (a == 64) { pedal = b >= 64; if (!pedal) for (int i = 0; i < 128; i++) if (held[i]) { held[i] = 0; post((Event){ EV_NOTE, i, 0 }); } }
        else if (a > 100 && a < 120) original_cc(a, b / 127.0f);
        else if (a == 120 || a == 123) { memset(held, 0, sizeof held); post((Event){ EV_PANIC, 0, 0 }); }
    }
}
static void midi_poll(double t) {
    static double retry; const char *test = getenv("MOSTRO_MIDI_TEST");     /* a pty stands in for USB */
    if (t > retry) {
        retry = t + 2;
        for (int i = 0; i < 2; i++) if (port[i].fd < 0) {
            port[i] = (Midi){ .fd = i == 0 ? midi_open_serial("/dev/ttyS4") : test ? open(test, O_RDWR | O_NONBLOCK | O_NOCTTY) : midi_open_usb() };
            if (port[i].fd >= 0) { printf("%s MIDI ready\n", port_name[i]); fflush(stdout); }
        }
    }
    for (int i = 0; i < 2; i++) {
        if (port[i].fd < 0) continue;
        unsigned char b[128]; long n = read(port[i].fd, b, sizeof b);
        if (n < 0 && errno != EAGAIN && errno != EINTR) { close(port[i].fd); port[i].fd = -1; continue; }
        for (long k = 0; k < n; k++) if (midi_parse(&port[i], b[k])) midi_message(&port[i]);
    }
}
static unsigned cycle(unsigned flags, const unsigned *d, int n) {      /* each one, all, none */
    unsigned all = 0; for (int i = 0; i < n; i++) all |= d[i];
    unsigned cur = flags & all, next = d[0];
    if (cur == all) next = 0;
    else for (int i = 0; i < n; i++) if (cur == d[i]) next = i + 1 < n ? d[i + 1] : all;
    return (flags & ~all) | next;
}
/* ---- live state for the web page (web/server.py), one JSON datagram per change and one a second ---- */
static void publish(double t, const int *down, const float *pos, const char *display, int dots) {
    static int fd = -2; static double last, beat; static char was[1024]; char b[1024]; int n = 0; const Params *p = &synth.p;
    if (t - last < 0.05) return;
    last = t; if (fd == -2) fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0) return;
    unsigned held = 0; for (int i = 0; i < BUTTONS; i++) held |= (unsigned)!!down[i] << i;
    int echo = 0; static const float beats[8] = { .25f, .5f, .75f, 1, 1.5f, 2, 1 / 3.0f, 2 / 3.0f };
    for (int i = 0; i < 8; i++) if (fabsf(beats[i] - p->echo_sync) < .01f) echo = i + 1;
#define ADD(...) n += snprintf(b + n, sizeof b - n, __VA_ARGS__)
    ADD("{\"engine\":%d,\"slot\":%d,\"name\":\"%s\",\"user\":%d,\"display\":\"%s\",\"dots\":%d,\"held\":%u,\"flags\":%u,\"sub\":%d,\"loop\":%d,\"layer\":%d,\"root\":%d,\"scale\":%d,\"octave\":%d,",
        p->engine, slot, sound, empty_slot() ? 2 : mine, display, dots, held, p->flags, sub_on(), looper.state, synth.layer.on ? synth.layer.p.engine : -1, root, scale, octave);
    ADD("\"fn\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d],", p->chord, p->arp == ARP_ACID ? 100 + p->pattern : p->arp, p->latch, p->gate, (int)(p->pump * 4 + .5f),
        (int)(p->reverb * 4 + .5f), echo, synth.layer.on ? (int)(synth.layer.mix * 10 + .5f) : p->engine == ENG_ACID ? (int)p->seed : p->engine >= ENG_GRAIN ? p->table + 1 : p->saws, (int)(p->drive * 4 + .5f), p->engine == ENG_ACID ? p->steps : (int)((p->engine == ENG_GRAIN ? p->spray : p->noise) * 4 + .5f), (int)(p->bpm + .5f));
    ADD("\"knob\":["); for (int i = 0; i < KNOBS; i++) ADD("%s%.2f", i ? "," : "", fmaxf(0, pos[i]));
    ADD("],\"rep\":%.2f,\"value\":[", echo_repeats(&synth) / ECHO_FB_MAX); for (int i = 0; i < KNOBS; i++) ADD("%s%.2f", i ? "," : "", knob_of(p, i));
    ADD("],\"cv\":"); if (!cv_show.on) ADD("null}");
    else {
        const float v[5] = { cv_show.gate, cv_show.pitch, cv_show.mod[0], cv_show.mod[1], cv_show.mod[2] };
        ADD("{\"note\":%d,\"v\":[", cv_show.note);
        for (int i = 0; i < 5; i++) if (v[i] < -50) ADD("%snull", i ? "," : ""); else ADD("%s%.1f", i ? "," : "", fmaxf(0, v[i]));
        ADD("]}}");
    }
#undef ADD
    if (n >= (int)sizeof b || (!strcmp(b, was) && t - beat < 1)) return;
    static const char name[] = "\0mostro-web"; struct sockaddr_un a = { .sun_family = AF_UNIX }; memcpy(a.sun_path, name, sizeof name - 1);
    sendto(fd, b, n, MSG_DONTWAIT, (struct sockaddr *)&a, offsetof(struct sockaddr_un, sun_path) + sizeof name - 1);
    strcpy(was, b); beat = t;                   /* nobody listening is fine */
}

/* ---- the preset menu of the web page: one datagram, "P" and a slot number ---- */
static void web_poll(void) {
    static int fd = -2; static const char name[] = "\0mostro-cmd"; char b[16]; long n;
    if (fd == -2) {
        struct sockaddr_un a = { .sun_family = AF_UNIX }; memcpy(a.sun_path, name, sizeof name - 1); fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
        if (fd >= 0 && bind(fd, (struct sockaddr *)&a, offsetof(struct sockaddr_un, sun_path) + sizeof name - 1)) { perror("web menu"); close(fd); fd = -1; }
    }
    int to = -1; while (fd >= 0 && (n = recv(fd, b, sizeof b - 1, 0)) > 0) { b[n] = 0; int v; char end; if (sscanf(b, "P%d%c", &v, &end) == 1 && v >= 0 && v < SLOTS) to = v; }
    if (to < 0) return;                         /* several at once: only the last counts */
    slot = to; const char *w = load_preset(); if (w) send_slot();
    printf("preset %d: %s\n", slot, w ? w : "empty"); fflush(stdout);
}
/* eco turned with tap held sets the repeats. Afterwards the amount stays until the knob is really turned again. */
typedef struct { float start; int on; float hold; } EcoKnob;
enum { EK_NOTHING, EK_AMOUNT, EK_REPEATS };
static void eco_press(EcoKnob *e, float x) { e->start = x; e->on = 0; }
static int eco_turn(EcoKnob *e, int tap, float x) {
    if (tap) {
        if (!e->on && fabsf(x - e->start) < .02f) return EK_NOTHING;        /* knob noise must not spoil a tempo tap */
        e->on = 1; e->hold = x; return EK_REPEATS;
    }
    if (e->hold >= 0 && fabsf(x - e->hold) < .03f) return EK_NOTHING;
    e->hold = -1; return EK_AMOUNT;
}
/* ---- gate and pitch jacks: the audio chip's line input ---- */
static void line_level(void) {                  /* -12 dB on both sides. The driver only offers 0 dB and may put it back */
    static int fd = -2; if (fd == -2) fd = open("/dev/i2c-2", O_RDWR | O_CLOEXEC);
    for (unsigned char r = 19; fd >= 0 && r <= 22; r += 3) {
        unsigned char v = 0; struct i2c_msg m[2] = { { 0x18, 0, 1, &r }, { 0x18, I2C_M_RD, 1, &v } }; struct i2c_rdwr_ioctl_data d = { m, 2 };
        if (ioctl(fd, I2C_RDWR, &d) < 0 || !(v & 4) || (v >> 3 & 15) == 8 || (v >> 3 & 15) > 8) continue;     /* off, done, or not connected */
        unsigned char w[2] = { r, (v & 0x87) | 8 << 3 }; struct i2c_msg o = { 0x18, 0, 2, w }; d = (struct i2c_rdwr_ioctl_data){ &o, 1 }; ioctl(fd, I2C_RDWR, &d);
    }
}
/* Exact gate and pitch readings for tools/tap_cv.py. Nobody listening is fine. */
static volatile float out_peak;                  /* loudest sample sent to the audio chip since the last reading, 1 is full */
static void cv_tap(double t, float left, float right, int note) {
    static int fd = -2; if (fd == -2) fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0) return;
    static const char name[] = "\0mostro-cv"; struct sockaddr_un a = { .sun_family = AF_UNIX }; memcpy(a.sun_path, name, sizeof name - 1);
    char b[64]; const int n = snprintf(b, sizeof b, "%.4f %.0f %.0f %d %.4f", t, left, right, note, out_peak); out_peak = 0;
    sendto(fd, b, n, MSG_DONTWAIT, (struct sockaddr *)&a, offsetof(struct sockaddr_un, sun_path) + sizeof name - 1);
}
static void cv_play(double t, int powered) {
    static snd_pcm_t *in; static CvNote c = { .note = -1 }; static double check, good, some_g, some_p; static int fails, told; int16_t b[2 * 480]; long n; int on = -1, off = -1;
    if (!in) {
        if (fails > 5 || t < check) return;
        check = t + 2; int e = snd_pcm_open(&in, "hw:Audio", PCM_CAPTURE, PCM_NONBLOCK);
        if (e >= 0 && (e = snd_pcm_set_params(in, PCM_S16_LE, PCM_RW_INTERLEAVED, 2, SR, 0, 40000)) >= 0) e = snd_pcm_start(in);
        if (e < 0) { fprintf(stderr, "gate and pitch: %s\n", snd_strerror(e)); if (in) snd_pcm_close(in); in = NULL; fails++; return; }
        good = t + 1; check = t + .3;
    }
    if (t > check) { line_level(); check = t + 1; }
    for (int more = 1; more && (n = snd_pcm_readi(in, b, 480)) > 0;) {
        more = n == 480;                        /* less: caught up. Asking again would find a frame or two each time and never leave */
        if (t < good) continue;
        const int m = n < 48 ? n : 48; float l = 0, r = 0; for (long i = n - m; i < n; i++) { l += b[2 * i]; r += b[2 * i + 1]; }     /* the newest millisecond */
        cv_note(&c, t, powered, l / m, r / m, &on, &off);
        cv_tap(t, l / m, r / m, c.note);
        if (!gate_empty(l / m, r / m)) some_g = t;
        if (!pitch_empty(l / m, r / m)) some_p = t;
        cv_show.note = c.note; cv_show.gate = t - some_g > .4 ? -99 : gate_volts(l / m, r / m); cv_show.pitch = t - some_p > .4 ? -99 : pitch_volts(l / m, r / m);
        if (on >= 0) { post((Event){ EV_NOTE, on, 100 }); midi_send(0x90, on, 100); if (told < 40) { told++; printf("cv note %d (%.2f) gate %.0f pitch %.0f\n", on, cv_pitch(l / m, c.raw), l / m, c.raw); fflush(stdout); } }
        if (off >= 0) { post((Event){ EV_NOTE, off, 0 }); midi_send(0x80, off, 0); }
    }
    if (n < 0 && n != -EAGAIN) { cv_note(&c, t, 0, 0, 0, &on, &off); if (off >= 0) { post((Event){ EV_NOTE, off, 0 }); midi_send(0x80, off, 0); } snd_pcm_recover(in, (int)n, 1); snd_pcm_start(in); good = t + .3; check = t + .1; }
}
/* The display shows a knob from 0 to 99 while it turns. Its reading always trembles a little, so only a real turn starts or prolongs that. */
typedef struct { float rest[KNOBS]; int k; double until; } KnobShow;
static void knob_show(KnobShow *s, int k, float x, int first, double t, double *show_until, int *shown) {
    if (first) { s->rest[k] = x; return; }
    if (fabsf(x - s->rest[k]) > .015f) { s->rest[k] = x; s->k = k; s->until = *show_until = t + 1.2; }
    if (s->k == k && t < *show_until && *show_until == s->until) *shown = (int)(x * 99 + .5f);     /* and nothing else took the display since */
}
#ifndef BUILD_MARK
#define BUILD_MARK "build unknown"
#endif
static void *panel(void *arg) {
    (void)arg; int in[BUTTONS] = { 0 }, down[BUTTONS] = { 0 }, mux[3], sounding[12], save_bad = 0, tap_used = 0, tap_ok = 0, fn_used = 0; EcoKnob eco = { 0, 0, -1 }; KnobShow turning = { .k = -1 };
    float pos[KNOBS]; double t_btn[BUTTONS] = { 0 }, tap = 0, t_tap = .5, repeat = 0, show_until = 0, status = now(); int shown = 0, at = 0, reported = 0; const double every = getenv("VERBOSE") ? 5 : 60;
    open_buttons();
    for (int i = 0; i < 3; i++) mux[i] = gpio_out(mux_pin[i], 0);
    for (int i = 0; i < LEDS; i++) { led[i] = gpio_out(led_pin[i], led_invert); led_was[i] = 0; }
    for (int i = 0; i < 12; i++) sounding[i] = -1;
    i2c = open("/dev/i2c-1", O_RDWR | O_CLOEXEC);
    unsigned char dir_a[2] = { 0, 0 }, dir_b[2] = { 1, 0 };
    if (i2c < 0 || ioctl(i2c, I2C_SLAVE, 0x20) < 0 || write(i2c, dir_a, 2) != 2 || write(i2c, dir_b, 2) != 2) perror("display");
    for (int i = 0; i < KNOBS; i++) pos[i] = -1;
    int cv_on = 0, cv_raw[3] = { CV_EMPTY, CV_EMPTY, CV_EMPTY }; long ticks = 0; SaveKeys guardar = { 0 };
    while (!stop) {
        double t = now(); ticks++; midi_poll(t); web_poll(); read_buttons(in);
        for (int i = 0; i < BUTTONS; i++) {
            int v = in[i];
            if (v == down[i] || t - t_btn[i] < 0.012) continue;
            down[i] = v; t_btn[i] = t; unsigned *f = &synth.p.flags;
            if (i >= B_KEY0) {
                int k = i - B_KEY0;
                if (!v) { if (sounding[k] >= 0) { post((Event){ EV_NOTE, sounding[k], 0 }); midi_send(0x80, sounding[k], 0); } sounding[k] = -1; }
                else if (down[B_TAP]) { shown = function(k); show_until = t + 1.5; tap_used = 1; tap = 0; repeat = t + .45; }
                else if (down[B_ESCALA] && down[B_TONO]) {      /* choose an engine: C is Trance, B is FM */
                    slot = first_slot[k < 11 ? k + 1 : ENG_FM]; load_preset(); send_slot();
                    show_until = 0; printf("engine %d, preset %d: %s\n", k + 1, slot, sound); fflush(stdout);
                }
                else if (down[B_ESCALA]) { scale = k; set_key(); shown = k + 1; show_until = t + 1.5; }
                else if (down[B_TONO]) { root = k; set_key(); shown = k; show_until = t + 1.5; }
                else { sounding[k] = key_note(k); post((Event){ EV_NOTE, sounding[k], 100 }); midi_send(0x90, sounding[k], 100); }
                continue;
            }
            if (i == B_GUARDAR_MAS || i == B_GUARDAR_MENOS) continue;   /* handled together below */
            if (i == B_TAP) {                   /* tempo counts from press to press, unless a key was used */
                if (v) { eco_press(&eco, pos[K_ECO]); tap_used = 0; tap_ok = t - tap > 0.27 && t - tap < 1.5; if (tap_ok) t_tap = t - tap; tap = t; }
                else if (tap_ok && !tap_used) {
                    synth.p.bpm = 60 / t_tap; synth.p.echo_time = t_tap; shown = (int)(synth.p.bpm + .5f) % 100; show_until = t + 1;
                }
                continue;
            }
            if (!v) continue;
            static const unsigned env[3] = { ENV_INDEX, ENV_RATIO, ENV_FEEDBACK }, lfo[4] = { LFO_INDEX, LFO_RATIO, LFO_FEEDBACK, LFO_PITCH };
            switch (i) {
            case B_SUB: set_sub(!sub_on()); midi_send(0xb0, 13, sub_on() ? 127 : 0); break;
            case B_ENV_RUTA: set_flags(ENV_INDEX | ENV_RATIO | ENV_FEEDBACK, cycle(*f, env, 3)); break;
            case B_LFO_RUTA: set_flags(LFO_INDEX | LFO_RATIO | LFO_FEEDBACK | LFO_PITCH, cycle(*f, lfo, 4)); break;
            case B_AMP: set_flags(ENV_AMP, ~*f); midi_send(0xb0, 14, *f & ENV_AMP ? 127 : 0); break;
            case B_SUSTAIN: set_flags(SUSTAIN, ~*f); midi_send(0xb0, 17, *f & SUSTAIN ? 127 : 0); break;
            case B_REC: post((Event){ EV_LOOP, 0, 0 }); break;
            case B_OCT_MENOS: case B_OCT_MAS:
                if (down[B_ESCALA] && down[B_TONO]) {       /* the two engines without a key of their own */
                    slot = first_slot[i == B_OCT_MAS ? ENG_WAVE : ENG_GRAIN]; load_preset(); send_slot(); show_until = 0;
                    printf("%s, preset %d: %s\n", i == B_OCT_MAS ? "wavetable" : "granular", slot, sound); fflush(stdout); break;
                }
                octave += i == B_OCT_MAS ? 1 : -1; octave = octave > 3 ? 3 : octave < -3 ? -3 : octave;
                shown = octave; show_until = t + 1; break;
            }
        }
        for (int k = 10; k < 12; k++) if (down[B_TAP] && tap_used && down[B_KEY0 + k] && sounding[k] < 0 && t > repeat) { shown = function(k); show_until = t + 1.5; repeat = t + .07; }
        int act = save_keys(&guardar, down[B_GUARDAR_MAS], down[B_GUARDAR_MENOS], t);
        if (act == SK_SAVE) {
            int ok = save_preset(); if (ok) send_slot();
            printf("preset %d: %s\n", slot, ok ? "saved" : "SAVE FAILED"); fflush(stdout);
            fn_used = 1; save_bad = !ok; show_until = now() + 1.2;
        } else if (act != SK_NONE) {
            /* alone: 1. With tap: 10. With escala and tono: a whole bank */
            const int by = down[B_ESCALA] && down[B_TONO] ? 100 : down[B_TAP] ? 10 : 1; if (by == 10) { tap_used = 1; tap = 0; }
            slot = (slot + (act == SK_NEXT ? by : SLOTS - by)) % SLOTS; show_until = 0;
            const char *w = load_preset(); if (w) send_slot();
            printf("preset %d: %s\n", slot, w ? w : "empty"); fflush(stdout);
        }
        if (t > show_until) fn_used = 0;
        /* one knob per pass keeps the keys responsive */
        int m = knob_pin[at].mux;
        if (m >= 0) { for (int b = 0; b < 3; b++) put(mux[b], m >> b & 1); usleep(200); adc(knob_pin[at].adc); }
        int raw = adc(knob_pin[at].adc);
        if (raw >= 0) {
            float x = fmaxf(0, fminf(1, (raw - 70) / 3900.0f));
            if (pos[at] < 0 || fabsf(x - pos[at]) > 0.004f || ((x == 0 || x == 1) && x != pos[at])) {
                int first = pos[at] < 0, old = (int)(pos[at] * 127 + .5f), cc = (int)(x * 127 + .5f); pos[at] = x;
                int to = at == K_ECO && !first ? eco_turn(&eco, down[B_TAP], x) : EK_AMOUNT;
                if (to == EK_REPEATS) {         /* with tap held, and then it is not a tempo tap */
                    set_repeats(x); shown = (int)(x * 99 + .5f); show_until = t + 1.5; tap_used = 1; tap = 0; if (cc != old) midi_send(0xb0, 116, cc);
                } else if (to == EK_AMOUNT) {
                    if (!first || at == K_VOLUMEN) knob(at, x);     /* preset 1 plays until a knob moves */
                    if (!first && cc != old) midi_send(0xb0, knob_cc[at], cc);
                    if (!fn_used) knob_show(&turning, at, x, first, t, &show_until, &shown);
                }
            }
        }
        at = (at + 1) % KNOBS;
        const int jack = ticks % 3, level = adc(cv_adc[jack]); if (level >= 0) cv_raw[jack] = level;
        cv_play(t, cv_on);
        if (jack == 2) { const int on = cv_on = cv_powered(cv_raw); for (int i = 0; i < 3; i++) { const float x = cv_jack(i, cv_raw[i], t); cv_in[i] = on ? x : 0; cv_show.mod[i] = x == 0 && abs(cv_raw[i] - CV_EMPTY) <= CV_STILL ? -99 : (CV_ZERO - cv_raw[i]) / 350.6f; } cv_show.on = on; }

        unsigned f = synth.p.flags; int ls = looper.state;
        set_led(L_ENV_INDICE, f & ENV_INDEX); set_led(L_ENV_RELACION, f & ENV_RATIO); set_led(L_ENV_FEEDBACK, f & ENV_FEEDBACK);
        set_led(L_SUB, sub_on()); set_led(L_AMP, f & ENV_AMP); set_led(L_SUSTAIN, f & SUSTAIN);
        set_led(L_LOOP, ls == LOOP_PLAY || (ls == LOOP_REC && fmod(t, 0.4) < 0.2));
        set_led(L_LFO_AFINACION, f & LFO_PITCH); set_led(L_LFO_FEEDBACK, f & LFO_FEEDBACK);
        set_led(L_LFO_RELACION, f & LFO_RATIO); set_led(L_LFO_INDICE, f & LFO_INDEX);
        const int num = t < show_until ? shown : slot % 100, dots = t < show_until ? 0 : slot / 100; char dis[4] = "--";
        const int blank = empty_slot() && t >= show_until && fmod(t, 0.8) > 0.55;
        if (fn_used && save_bad) { segments(0, 0x79); segments(1, 0x50); strcpy(dis, "Er"); }
        else if (fn_used) { segments(0, 0x40); segments(1, 0x40); }
        else if (blank) { segments(0, 0); segments(1, 0); strcpy(dis, "  "); }      /* nothing stored here: the number blinks */
        else { number(num, dots); dis[0] = num < 0 ? '-' : '0' + num / 10 % 10; dis[1] = '0' + abs(num) % 10; }
        publish(t, down, pos, dis, fn_used || blank ? 0 : dots);
        if (t - status > every && every == 60 && dropouts == reported) { status = t; ticks = 0; }     /* log only news */
        else if (t - status > every) {
            reported = dropouts;
            printf("MIDI in %lu, dropouts %d, panel pass %.1f ms, knobs", midi_in_count, dropouts, (t - status) * 1000 / ticks);
            for (int i = 0; i < KNOBS; i++) printf(" %.2f", pos[i]);
            printf("\n"); fflush(stdout); status = t; ticks = 0;
        }
        usleep(1500);
    }
    for (int i = 0; i < LEDS; i++) set_led(i, 0);
    int out = 0; if (port[1].fd >= 0) ioctl(port[1].fd, _IOW('W', 0x30, int), &out);    /* drop unsent MIDI so exit is quick */
    if (port[0].fd >= 0) ioctl(port[0].fd, TCFLSH, TCOFLUSH);
    segments(0, 0); segments(1, 0); return NULL;
}

/* ---- audio ---- */
static int die(const char *what, int e) { fprintf(stderr, "%s: %s\n", what, snd_strerror(e)); return 1; }
int main(void) {
    int e; led_invert = getenv("LED_INVERT") != NULL; mkdir("presets", 0755);
    signal(SIGINT, on_stop); signal(SIGTERM, on_stop);
    snd_mixer_t *m;
    if ((e = snd_mixer_open(&m, 0)) < 0 || (e = snd_mixer_attach(m, "hw:Audio")) < 0 ||
        (e = snd_mixer_selem_register(m, NULL, NULL)) < 0 || (e = snd_mixer_load(m)) < 0) return die("mixer", e);
    for (snd_mixer_elem_t *x = snd_mixer_first_elem(m); x; x = snd_mixer_elem_next(x))
    {
        const char *name = snd_mixer_selem_get_name(x);
        if (!strcmp(name, "PGA")) snd_mixer_selem_set_capture_volume_all(x, 0);            /* gate and pitch */
        if (!strcmp(name, "PCM")) snd_mixer_selem_set_playback_volume_all(x, 127);
        if (!strcmp(name, "Line DAC")) snd_mixer_selem_set_playback_volume_all(x, 118);  /* balanced output: 0 dB, the chip starts at -23.5 */
        if (!strcmp(name, "Line")) snd_mixer_selem_set_playback_volume_all(x, 3);        /* and 3 dB more, about the most it has without clipping */
    }
    snd_pcm_t *pcm;
    if ((e = snd_pcm_open(&pcm, "hw:Audio", PCM_PLAYBACK, 0)) < 0) return die("open", e);
    if ((e = snd_pcm_set_params(pcm, PCM_S16_LE, PCM_RW_INTERLEAVED, 2, SR, 0, 12000)) < 0) return die("format", e);
    unsigned long buffer, period; snd_pcm_get_params(pcm, &buffer, &period);
    synth_init(&synth, 4); synth.p.volume = 0; load_preset(); if (!tables_load()) printf("tables.bin is missing: granular and wavetable are silent\n");
    struct sched_param sp = { .sched_priority = 70 };
    int rt = pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) == 0;
    pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
    pthread_t th; if (pthread_create(&th, &a, panel, NULL)) { perror("panel"); return 1; }
    printf("MOSTRO running, " BUILD_MARK ", buffer %lu frames, real-time priority %s\n", buffer, rt ? "on" : "off"); fflush(stdout);
    static Master loudness;
    while (!stop) {
        int16_t out[BLOCK * 2]; float L[BLOCK], R[BLOCK];
        while (tail != head) {
            Event v = ring[tail % 256]; tail = tail + 1;
            if (v.type == EV_LOOP) {
                int was = looper.state; loop_press(&looper);
                if (was != LOOP_IDLE) perf_panic(&synth);
            } else if (v.type == EV_PANIC) {
                perf_panic(&synth);
            } else { loop_add(&looper, v.note, v.vel); perf_on(&synth, v.note, v.vel); }
        }
        LoopEvent le; while (loop_next(&looper, &le)) perf_on(&synth, le.note, le.vel);
        loop_tick(&looper); perf_tick(&synth); cv_smooth(); synth_render(&synth, L, R); master(&loudness, L, R);
        { float top = 0; for (int i = 0; i < BLOCK; i++) top = fmaxf(top, fabsf(L[i])); if (top > out_peak) out_peak = top; }
        for (int n = 0; n < BLOCK; n++) { out[2 * n] = (int16_t)(L[n] * 32000); out[2 * n + 1] = (int16_t)(R[n] * 32000); }
        for (long done = 0; done < BLOCK && !stop;) {
            long w = snd_pcm_writei(pcm, out + 2 * done, BLOCK - done);
            if (w >= 0) { done += w; continue; }
            dropouts++; if ((e = snd_pcm_recover(pcm, (int)w, 1)) < 0) { stop = 1; pthread_join(th, NULL); return die("write", e); }
        }
    }
    pthread_join(th, NULL); snd_pcm_close(pcm); snd_mixer_close(m); return 0;
}
