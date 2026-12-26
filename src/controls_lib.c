/* The real firmware as a library, so tools/check_controls.py can turn its knobs without the hardware. */
#define main mostro_main
#include "mostro.c"
#undef main
void t_load(int s) { synth_init(&synth, 4); synth.p.volume = .5f; root = scale = octave = 0; slot = s; load_preset(); synth.p.volume = .3f; synth.p.level = 1; }
Params *t_params(void) { return &synth.p; }
Layer *t_layer(void) { return &synth.layer; }
float t_pos(int second, int k) { return knob_of(second ? &synth.layer.p : &synth.p, k); }
void t_sub(void) { set_sub(!sub_on()); }
void t_knob(int k, float x) { knob(k, x); }
int t_fn(int k) { return function(k); }
void t_note(int n, int v) { perf_on(&synth, n, v); }
int t_key(int k, int s, int r, int o) { scale = s; root = r; octave = o; set_key(); return key_note(k); }
int t_save(void) { return save_preset(); }
int t_slot(int s) { if (s >= 0) slot = s; return slot; }
int t_loadslot(void) { return load_preset() != NULL; }
void t_repeats(float x) { set_repeats(x); }
float t_fb(void) { return synth.echo_fb; }
void t_cc(int a, int b) { Midi m = { .status = 0xb0, .data = { a, b } }; midi_message(&m); }
int t_eco(int press, int tap, float x) { static EcoKnob e = { 0, 0, -1 }; if (press) { eco_press(&e, x); return 0; } return eco_turn(&e, tap, x); }
void t_cv(int i, float x) { synth.cv[i] = x; }
float t_cvlevel(int raw) { return cv_level(raw); }
float t_cvjack(int raw, double t) { return cv_jack(0, raw, t); }
float t_pitch(float l, float r) { return cv_pitch(l, r); }
void t_cvnote(int reset, double t, int powered, float l, float r, int *o) { static CvNote c; if (reset) c = (CvNote){ .note = -1 }; cv_note(&c, t, powered, l, r, o, o + 1); }
float t_cvof(int i, int a, int b, int c) { int r[3] = { a, b, c }; return cv_powered(r) ? cv_level(r[i]) : 0; }
void t_knobshow(int reset, int k, float x, int first, double t, double *until, int *shown) { static KnobShow s; if (reset) s = (KnobShow){ .k = -1 }; knob_show(&s, k, x, first, t, until, shown); }
int t_octave(void) { return octave; }
int t_sounding(int *o) { int n = 0; for (int i = 0; i < MAX_GROUPS * 4; i++) if (synth.v[i].gate && synth.v[i].note >= 0) o[n++] = synth.v[i].note; return n; }
int t_mine(void) { return mine; }
const char *t_name(void) { return sound; }
int t_first(int e) { return first_slot[e]; }
/* Renders n blocks. steps receives the block of every new note start. */
int t_render(float *out, int n, int *steps, int max) {
    static uint32_t age[MAX_GROUPS * 4]; int c = 0;
    for (int i = 0; i < n; i++) {
        float L[BLOCK], R[BLOCK]; perf_tick(&synth); synth_render(&synth, L, R); int hit = 0;
        for (int k = 0; k < MAX_GROUPS * 4; k++) { if (synth.v[k].age != age[k] && synth.v[k].note >= 0) hit = 1; age[k] = synth.v[k].age; }
        if (hit && i && c < max) steps[c++] = i;
        for (int j = 0; j < BLOCK; j++) { *out++ = L[j]; *out++ = R[j]; }
    }
    return c;
}
