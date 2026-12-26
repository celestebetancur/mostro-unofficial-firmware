#include "dsp.h"

/* The second engine of a layered sound. It has its own voices and follows every note of the main one. */
static Synth second;
static Synth *under(Synth *s) {
    if (!s->layer.on || s == &second) return NULL;
    second.p = s->layer.p; second.bend = s->bend; second.mod = s->mod; memcpy(second.cv, s->cv, sizeof s->cv); second.limit = LAYER_VOICES; second.groups = s->groups; return &second;
}
int second_gates(int *note) { int n = 0; for (int i = 0; i < MAX_GROUPS * 4; i++) if (second.v[i].gate) { n++; *note = second.v[i].note; } return n; }     /* for src/test.c */
static void prepare(Synth *s, int groups);
void synth_init(Synth *s, int groups) { prepare(&second, groups); prepare(s, groups); }

static void prepare(Synth *s, int groups) {
    tables_load(); memset(s, 0, sizeof *s);
    s->groups = groups < 1 ? 1 : groups > MAX_GROUPS ? MAX_GROUPS : groups;
    s->p = (Params){ .ratio = 2, .index = 1.5f, .feedback = 0.1f, .attack = 0.005f, .decay = 0.6f,
        .env_amount = 0.7f, .lfo_hz = 5, .lfo_amount = 0, .sub = 0.3f, .volume = 0.7f, .level = 1,
        .flags = ENV_INDEX | ENV_AMP | SUSTAIN };
    s->p.echo_time = 0.35f; s->echo_at = 16800; s->echo_fade = s->pump_g = s->gate_g = 1; s->rnd = 1; s->step = -1;
    s->p.bpm = 138; s->p.saws = 7; s->p.steps = 16; s->p.cut = 0.7f; s->p.shape = 0.4f; s->p.accent = 0.5f; s->p.spray = 0.3f; s->p.dens = 0.5f;
    s->rng = (vi){ 1, 77777, -1234567, 987654321 };
    for (int i = 0; i < MAX_GROUPS * 4; i++) s->v[i].note = -1;
}

void synth_note_on(Synth *s, int note, int velocity) {
    if (velocity <= 0) { synth_note_off(s, note); return; }
    Synth *u = under(s); if (u) synth_note_on(u, note + 12 * s->layer.octave, velocity);
    if (s->p.flags & LFO_SYNC) s->lfo = 0;
    const float acc = s->p.engine == ENG_ACID ? s->p.accent * velocity / 127 : 0;     /* by hand, harder notes accent more */
    if (s->p.flags & MONO) {
        for (int i = 1; i < voices(s); i++) s->v[i].gate = 0;
        if (s->nheld == 16) memmove(s->held, s->held + 1, --s->nheld * sizeof(int));
        s->held[s->nheld++] = note;
        Voice *v = &s->v[0];
        if (v->note < 0) v->pitch = note;       /* glide only from a sounding note */
        v->fstage = 0; v->slide = 0; v->acc = acc; v->t = 0; v->fresh = 1; 
        v->note = note; v->vel = velocity / 127.0f; v->gate = 1; v->stage = 0; v->age = s->clock;
        return;
    }
    int best = 0, n = voices(s); float score = 1e30f;
    for (int i = 0; i < n; i++) {       /* same note, then idle, released, oldest */
        Voice *v = &s->v[i];
        float q = v->note == note ? -1 : v->note < 0 ? 0 :
                  (v->gate ? 1e10f : 1e5f) - (float)(s->clock - v->age);
        if (q < score) { score = q; best = i; }
    }
    Voice *v = &s->v[best];
    v->fstage = 0; v->slide = 0; v->acc = acc; v->t = 0; v->fresh = 1; 
    v->note = note; v->pitch = note; v->vel = velocity / 127.0f; v->gate = 1; v->stage = 0; v->age = s->clock;
}

void synth_note_off(Synth *s, int note) {
    Synth *u = under(s); if (u) synth_note_off(u, note + 12 * s->layer.octave);
    int k = 0;
    for (int i = 0; i < s->nheld; i++) if (s->held[i] != note) s->held[k++] = s->held[i];
    s->nheld = k;
    if ((s->p.flags & MONO) && k && s->v[0].note == note) { s->v[0].note = s->held[k - 1]; return; }
    for (int i = 0; i < voices(s); i++) if (s->v[i].note == note) s->v[i].gate = 0;
}

void synth_all_off(Synth *s) { Synth *u = under(s); if (u) synth_all_off(u); s->nheld = 0; for (int i = 0; i < MAX_GROUPS * 4; i++) s->v[i].gate = 0; }
void synth_acid_off(Synth *s) { Synth *u = under(s); if (u) synth_acid_off(u); for (int i = 0; i < 4; i++) s->v[i].gate = 0; }

/* One step of an acid line on one voice. A slide keeps the envelopes running. */
void synth_acid(Synth *s, int voice, int note, int accent, int slide, float level) {
    Synth *u = under(s); if (u) synth_acid(u, voice, note + 12 * s->layer.octave, accent, slide, level);
    Voice *v = &s->v[voice]; int tie = slide && v->gate && v->note >= 0;
    v->slide = tie; v->note = note; if (!tie) { v->pitch = note; v->stage = v->fstage = 0; v->level = 0; v->t = 0; v->fresh = 1; }
    if (!tie && !voice && s->p.flags & LFO_SYNC) s->lfo = 0;
    v->acc = !accent ? 0 : s == &second && s->p.engine != ENG_ACID ? .5f : s->p.accent; v->vel = (0.75f + 0.25f * v->acc) * level; v->gate = 1; v->age = s->clock;
}

static float envelope(Voice *v, const Params *p) {
    const float dt = (float)BLOCK / SR;
    if (!v->gate && v->stage == 0) v->stage = 1;
    if (v->stage == 0) {
        v->level += dt / fmaxf(p->attack, 0.001f);
        if (v->level >= 1) { v->level = 1; v->stage = 1; }
    } else if (!(v->gate && (p->flags & SUSTAIN))) {
        v->level -= v->level * fminf(1, dt * 4 / fmaxf(p->decay, 0.005f));
        if (v->level < 0.001f) v->level = 0;
    }
    return v->level;
}

static void fm_render(Synth *s, float *mono) {
    const Params *p = &s->p; const unsigned f = p->flags;
    s->lfo += p->lfo_hz * BLOCK / SR; s->lfo -= floorf(s->lfo);
    const float wave = sinf(6.2831853f * s->lfo), lfo = wave * p->lfo_amount, bend = s->bend + wave * s->mod * 0.6f;
    const float glide = (f & MONO) && p->glide > 0.002f ? 1 - expf(-4.0f * BLOCK / (SR * p->glide)) : 1;
    const vf step = splat(1.0f / BLOCK), sub = splat(p->sub), nz = splat(p->noise * 0.5f);
    float ratio = p->ratio, ind = p->index;
    if (s->cv[0] != 0) { float x = with_cv(sqrtf(ind / 10), s->cv[0]); ind = 10 * x * x; }     /* same curve as the knob */
    if (s->cv[1] != 0) { const float x = (ratio - .5f) / 4.5f; if (x <= 1 || s->cv[1] < 0) ratio = .5f + 4.5f * with_cv(x, s->cv[1]); }
    const float feedback = with_cv(p->feedback, s->cv[2]);
    vf mix[BLOCK]; memset(mix, 0, sizeof mix);
    for (int gi = 0; gi < voices(s) / 4; gi++) {
        Group *g = &s->g[gi]; vi dc, dm; vf index, fb, amp; int live = 0;
        for (int k = 0; k < 4; k++) {
            Voice *v = &s->v[gi * 4 + k];
            float e = 0, hz = 0, r = ratio, ix = ind, b = feedback, a = 0;
            if (v->note >= 0) {
                live = 1; e = envelope(v, p);
                float m = e * p->env_amount;
                v->pitch += (v->note - v->pitch) * glide;
                hz = 440 * exp2f((v->pitch - 69 + (f & LFO_PITCH ? lfo * 2 : 0) + bend) / 12);
                if (f & ENV_INDEX) ix *= 1 - p->env_amount + m;
                if (f & ENV_RATIO) r *= 1 + m;
                if (f & ENV_FEEDBACK) b *= 1 - p->env_amount + m;
                if (f & LFO_INDEX) ix *= 1 + lfo;
                if (f & LFO_RATIO) r *= 1 + 0.5f * lfo;
                if (f & LFO_FEEDBACK) b *= 1 + lfo;
                a = v->vel * (f & ENV_AMP ? e : v->gate ? 1 : 0);
                a = g->amp[k] + (a - g->amp[k]) * 0.3f;         /* about 2 ms, avoids clicks */
                if (!v->gate && a < 0.002f && g->amp[k] < 0.002f) { v->note = -1; v->level = 0; a = 0; }
            }
            float mhz = fminf(hz * r, 0.45f * SR);
            dc[k] = (int32_t)(hz * (4294967296.0f / SR));
            dm[k] = (int32_t)(mhz * (4294967296.0f / SR));
            index[k] = ix * 0.15915494f; fb[k] = b * 0.25f; amp[k] = a;
        }
        if (!live) { g->amp = splat(0); continue; }
        vi pc = g->pc, pm = g->pm, ps = g->ps; vf f1 = g->fb1, f2 = g->fb2;
        vf I = g->index, B = g->fb, A = g->amp;         /* ramp to avoid zipper noise */
        const vf di = (index - I) * step, db = (fb - B) * step, da = (amp - A) * step;
        const vi ds = dc >> 1;
        for (int n = 0; n < BLOCK; n++) {
            pc += dc; pm += dm; ps += ds; I += di; B += db; A += da;
            vf m = sine(pm + cycles((f1 + f2) * B)); f2 = f1; f1 = m;
            mix[n] += (sine(pc + cycles(m * I)) + sub * sine(ps)) * A;
        }
        if (p->noise > 0) { A = g->amp; for (int n = 0; n < BLOCK; n++) { A += da; mix[n] += white(&s->rng) * nz * A; } }
        *g = (Group){ pc, pm, ps, f1, f2, index, fb, amp };
    }
    for (int n = 0; n < BLOCK; n++) mono[n] = (mix[n][0] + mix[n][1] + mix[n][2] + mix[n][3]) * 0.25f;
}

static void clear_voices(Synth *s) {
    for (int i = 0; i < MAX_GROUPS * 4; i++) { s->v[i].note = -1; s->v[i].gate = 0; s->v[i].level = 0; }
    for (int i = 0; i < MAX_GROUPS; i++) s->g[i].amp = splat(0);
    memset(s->va, 0, sizeof s->va); memset(s->gr, 0, sizeof s->gr); for (int i = 0; i < VAG; i++) s->wpos[i] = -1; s->nheld = 0; s->cur_engine = s->p.engine;
}
void synth_switch(Synth *s) {                   /* voices do not carry over between engines */
    Synth *u = under(s); const int limit = u ? LAYER_VOICES : 0;
    if (s->cur_engine == s->p.engine && s->limit == limit && (!u || u->cur_engine == u->p.engine)) return;
    s->limit = limit; clear_voices(s); if (u) clear_voices(u);
}
static void engine(Synth *s, float *L, float *R) {
    s->clock++;
    if (s->p.engine == ENG_FM) { fm_render(s, L); memcpy(R, L, BLOCK * sizeof(float)); }
    else va_render(s, L, R);
}

void synth_render(Synth *s, float *L, float *R) {
    synth_switch(s); engine(s, L, R);
    if (s->p.engine != ENG_GRAIN) capture(L, R);
    Synth *u = under(s);
    if (u) {                                    /* both at full level in the middle; the balance fades one of them out */
        float l[BLOCK], r[BLOCK]; engine(u, l, r); const float m = s->layer.mix, a = fminf(1, 2 - 2 * m), b = fminf(1, 2 * m) * s->layer.p.level;
        for (int n = 0; n < BLOCK; n++) {
            const float t = (n + 1) * (1.0f / BLOCK), x = s->mix_a + (a - s->mix_a) * t, y = s->mix_b + (b - s->mix_b) * t;
            L[n] = L[n] * x + l[n] * y; R[n] = R[n] * x + r[n] * y;
        }
        s->mix_a = a; s->mix_b = b;
    }
    fx_render(s, L, R);
}
