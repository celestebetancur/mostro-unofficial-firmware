/* The engines besides FM (granular and wavetable sources are in grain.c): oscillators per engine, then a stereo resonant low-pass per voice. */
#include "dsp.h"
#define EACH for (int n = 0; n < BLOCK; n++)
static const float spread[7] = { 0, .0199f, -.0195f, .0622f, -.0629f, .1075f, -.1100f }, pan[7] = { 0, -.6f, .6f, .85f, -.85f, -1, 1 };

/* n detuned saws. pw above 0 turns them into pulses of that width (0.5 is square). */
static void swarm(VGroup *g, vf hz, int count, float detune, float pulse, float pw, float level, vf *L, vf *R) {
    const float norm = level / sqrtf(count);
    for (int k = 0; k < count; k++) {
        vf f = hz * splat(1 + spread[k] * detune); vi d = toint(f * splat(4294967296.0f / SR / 256)) << 8; vf r;
        for (int j = 0; j < 4; j++) r[j] = SR / (2 * fmaxf(f[j], 1));
        const vf gl = splat(norm * (1 - .7f * pan[k])), gr = splat(norm * (1 + .7f * pan[k]));
        vi ph = g->ph[k]; const vi w = (vi){ 0, 0, 0, 0 } + (int)(pw * 4294967040.0f > 2147483647.0f ? pw * 4294967040.0f - 4294967296.0f : pw * 4294967040.0f);
        if (pulse > 0) { const vf m = splat(pulse); EACH { ph += d; vf x = saw(ph, r) - m * saw(ph + w, r); L[n] += x * gl; R[n] += x * gr; } }
        else EACH { ph += d; vf x = saw(ph, r); L[n] += x * gl; R[n] += x * gr; }
        g->ph[k] = ph;
    }
}
static inline vi step_of(vf hz) { return toint(hz * splat(4294967296.0f / SR / 256)) << 8; }

static void organ(VGroup *g, vf hz, float shape, float rot, vf *L, vf *R) {
    static const int mult[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };
    static const float reg[3][8] = { { .8f,1,.1f,.1f,0,0,0,0 }, { .8f,.9f,.8f,.6f,.2f,.2f,0,0 }, { .6f,.9f,.6f,.7f,.6f,.6f,.5f,.6f } };
    int a = shape < .5f ? 0 : 1; float m = shape * 2 - a; vi d = step_of(hz * splat(.5f)), p0 = g->ph[0];
    vf bus[2][BLOCK]; memset(bus, 0, sizeof bus);
    for (int k = 0; k < 8; k++) {
        float w = (reg[a][k] + (reg[a + 1][k] - reg[a][k]) * m) * .4f; vi ph = p0 * mult[k], dk = d * mult[k]; vf wv, *o = bus[k > 3];
        for (int j = 0; j < 4; j++) wv[j] = hz[j] * mult[k] * .5f < 18000 ? w : 0;
        if (w > .001f) EACH { ph += dk; o[n] += sine(ph) * wv; }
    }
    const vf la = splat(1 + .25f * rot), ra = splat(1 - .25f * rot), lb = splat(1 + .5f * rot), rb = splat(1 - .5f * rot);
    EACH { L[n] += bus[0][n] * la + bus[1][n] * lb; R[n] += bus[0][n] * ra + bus[1][n] * rb; }
    g->ph[0] = p0 + d * BLOCK;
}

static void formants(VGroup *g, float shape, vf *L, vf *R) {
    static const float F[5][3] = { { 730,1090,2440 }, { 530,1840,2480 }, { 270,2290,3010 }, { 570,840,2410 }, { 300,870,2240 } }, A[3] = { 1, .6f, .35f };
    float x = shape * 3.999f; int i = (int)x; x -= i; vf il[BLOCK], ir[BLOCK];
    memcpy(il, L, sizeof il); memcpy(ir, R, sizeof ir);
    EACH { L[n] *= splat(.12f); R[n] *= splat(.12f); }
    for (int k = 0; k < 3; k++) {
        float fc = F[i][k] * powf(F[i + 1][k] / F[i][k], x); const vf f = splat(2 * sinf(3.14159265f * fc / SR)), q = splat(.09f), a = splat(A[k] * .45f);
        for (int c = 0; c < 2; c++) {
            vf lo = g->sv[c][k][0], bp = g->sv[c][k][1], *o = c ? R : L; const vf *in = c ? ir : il;
            EACH { lo += f * bp; bp += f * (in[n] - lo - q * bp); o[n] += bp * a; }
            g->sv[c][k][0] = lo; g->sv[c][k][1] = bp;
        }
    }
}

/* Four strings at once. They share the write position, so only the delayed reads are per string. */
static void strings(Synth *s, int gi, vf hz, float bright, float t60, vf *L, vf *R) {
    static const vf side = { .85f, 1.15f, .95f, 1.05f }; vf *b = s->ks[gi], lp = s->ks_lp[gi]; const unsigned p = s->ks_pos;
    const float damp = .5f * (1 - bright) + .02f; vf fr, fb, ex = splat(0), old; int d[4], left[4], burst = 0;
    for (int k = 0; k < 4; k++) {
        int i = gi * 4 + k; Voice *v = &s->v[i]; float D = fmaxf(4, fminf(2040, SR / fmaxf(hz[k], 24)) - damp);
        if (v->note >= 0 && v->fresh) { v->fresh = 0; s->ks_burst[i] = (int)D + 1; for (int n = 0; n < 2048; n++) ((float *)&b[n])[k] = 0; lp[k] = 0; }
        float t = v->gate || (s->p.flags & SUSTAIN) ? t60 : .12f; fb[k] = v->note < 0 ? 0 : expf(-6.9078f * D / (SR * t));
        d[k] = (int)D; fr[k] = D - d[k]; old[k] = ((float *)&b[(p - d[k] - 1) & 2047])[k]; left[k] = s->ks_burst[i]; burst |= left[k] > 0;
    }
    const float *f = (const float *)b; const vf keep = splat(damp), pass = splat(1 - damp), sl = side, sr = splat(2) - side;
    EACH {
        unsigned q = p + n; vf y = { f[((q - d[0]) & 2047) * 4], f[((q - d[1]) & 2047) * 4 + 1], f[((q - d[2]) & 2047) * 4 + 2], f[((q - d[3]) & 2047) * 4 + 3] };
        vf x = y + (old - y) * fr; old = y; lp = x * pass + lp * keep; vf w = lp * fb;
        if (burst) { for (int k = 0; k < 4; k++) ex[k] = left[k]-- > 0 ? .6f : 0; w += white(&s->rng) * ex; }
        b[q & 2047] = w; L[n] += x * sl; R[n] += x * sr;
    }
    for (int k = 0; k < 4; k++) { s->ks_burst[gi * 4 + k] = left[k] > 0 ? left[k] : 0; if (fabsf(lp[k]) < 1e-12f) lp[k] = 0; }
    s->ks_lp[gi] = lp;
}

/* One drum per key, from C: kick, rim, snare, clap, snare 2, low tom, closed hat, mid tom, pedal hat, high tom, open hat, crash. */
static const struct { float f0, f1, sweep, tone, noise, hp, len; } kit[12] = {
    { 260,48,.035f,1.3f,.10f,.5f,.38f }, { 1750,1650,.01f,.7f,.15f,.6f,.03f }, { 280,185,.02f,.65f,.75f,.25f,.17f }, { 900,900,.1f,0,1,.35f,.20f },
    { 330,220,.03f,.5f,.9f,.45f,.24f }, { 160,82,.08f,1.1f,.08f,.3f,.36f }, { 8000,8000,1,.05f,.6f,.93f,.045f }, { 220,118,.07f,1.05f,.08f,.3f,.30f },
    { 7000,7000,1,.05f,.5f,.88f,.09f }, { 300,165,.06f,1,.08f,.3f,.26f }, { 8300,8300,1,.05f,.6f,.92f,.38f }, { 5200,5200,1,.06f,.6f,.80f,1.5f } };
static void drums(Synth *s, VGroup *g, int gi, float shape, float bend, vf *L, vf *R) {
    vf hz = splat(0), tone = splat(0), nz = splat(0), hp = splat(0); float tune = exp2f(shape * 2 - .8f + bend / 12), len = .3f + s->p.decay * 1.4f;
    for (int k = 0; k < 4; k++) {
        Voice *v = &s->v[gi * 4 + k]; if (v->note < 0) continue;
        int d = ((v->note % 12) + 12) % 12; float t = v->t, a = expf(-t * 5 / (kit[d].len * len));
        if (v->fresh) { v->fresh = 0; g->ph[0][k] = 0; g->tone[k] = kit[d].tone; g->nz[k] = kit[d].noise * .7f / (1.02f - kit[d].hp); }
        hz[k] = (kit[d].f1 + (kit[d].f0 - kit[d].f1) * expf(-t / kit[d].sweep)) * tune; tone[k] = kit[d].tone * a;
        nz[k] = kit[d].noise * .7f / (1.02f - kit[d].hp) * (d == 3 && t < .03f ? expf(-fmodf(t, .01f) * 250) : d == 0 ? expf(-t * 150) : a); hp[k] = kit[d].hp;
        if (a < .002f) v->note = -1;
    }
    vi d = step_of(vmin(hz, splat(16000))), ph = g->ph[0]; vf T = g->tone, Z = g->nz, lp = g->hp; const vf st = splat(1.0f / BLOCK), dt = (tone - T) * st, dz = (nz - Z) * st;
    EACH { T += dt; Z += dz; ph += d; vf w = white(&s->rng); lp += (w - lp) * hp; vf x = sine(ph) * T + (w - lp) * Z; L[n] += x; R[n] += x; }
    g->ph[0] = ph; g->tone = tone; g->nz = nz; g->hp = lp;
}

void va_render(Synth *s, float *Lo, float *Ro) {
    const Params *p = &s->p; const unsigned f = p->flags; const int eng = p->engine; const float dt = (float)BLOCK / SR;
    const float cut = with_cv(p->cut, s->cv[0]), shape = with_cv(p->shape, s->cv[1]), reso = with_cv(p->reso, s->cv[2]);
    s->lfo += p->lfo_hz * dt; s->lfo -= floorf(s->lfo);
    const float wave = sinf(6.2831853f * s->lfo), lfo = wave * p->lfo_amount, bend = s->bend + wave * s->mod * .6f + (f & LFO_PITCH ? lfo * 2 : 0);
    const float rel = p->release > 0 ? p->release : p->decay, gm = (f & MONO) && p->glide > .002f ? 1 - expf(-4 * dt / p->glide) : 1;
    const float gs = 1 - expf(-4 * dt / fmaxf(.03f, p->glide > .002f ? p->glide : .06f));
    vf ML[BLOCK], MR[BLOCK]; memset(ML, 0, sizeof ML); memset(MR, 0, sizeof MR);
    for (int gi = 0; gi < voices(s) / 4; gi++) {
        VGroup *g = &s->va[gi]; vf hz = splat(20), G = g->G, K = g->K, D = g->D, amp = splat(0); int live = 0; float emax = 0;
        for (int k = 0; k < 4; k++) {
            Voice *v = &s->v[gi * 4 + k]; if (v->note < 0) continue;
            live = 1; v->t += dt;
            if (!v->gate && v->stage == 0) v->stage = 1;
            if (v->stage == 0) { v->level += dt / fmaxf(eng == ENG_ACID ? .002f : p->attack, .0015f); if (v->level >= 1) { v->level = 1; v->stage = 1; } }
            else if (!v->gate) v->level -= v->level * fminf(1, dt * 4 / fmaxf(rel, .01f));
            else if (!(f & SUSTAIN)) v->level -= v->level * fminf(1, dt * 3 / fmaxf(p->decay, .01f));
            float at = eng == ENG_ACID ? .002f : p->attack, fd = p->decay * (1 - .6f * v->acc);
            if (v->fstage == 0) { v->fenv += dt / fmaxf(at, .0015f); if (v->fenv >= 1) { v->fenv = 1; v->fstage = 1; } }
            else v->fenv -= v->fenv * fminf(1, dt * 4 / fmaxf(fd, .01f));
            float e = v->fenv; emax = fmaxf(emax, e);
            v->pitch += (v->note - v->pitch) * (v->slide ? gs : gm);
            hz[k] = 440 * exp2f((v->pitch - 69 + bend - p->penv * 12 * expf(-v->t * 14)) / 12);
            float oct = cut * 9.6f + (eng == ENG_NOISE ? 1.f : .4f) * (v->pitch - 60) / 12 + v->acc * 1.2f * e;
            if (f & ENV_INDEX) oct += p->env_amount * e * 6 * (.6f + .4f * v->vel);
            if (f & LFO_INDEX) oct += lfo * 3;
            float fc = fmaxf(30, fminf(19000, 25 * exp2f(oct))), q = reso + v->acc * .15f;
            if (eng == ENG_GRAIN) q = .12f;     /* its feedback knob is grain size, below */
            else if (f & ENV_FEEDBACK) q += p->env_amount * e * .5f;
            if (f & LFO_FEEDBACK && eng != ENG_GRAIN) q += lfo * .4f;
            float t = tanf(3.14159265f * fc / SR), G1 = t / (1 + t), k1 = fmaxf(0, fminf(1.05f, q)) * 4;
            G[k] = G1; K[k] = k1; D[k] = 1 / (1 + k1 * G1 * G1 * G1 * G1);
            float a = v->vel * (1 + v->acc * .5f) * (eng == ENG_DRUM ? 1 : f & ENV_AMP ? v->level : v->gate ? 1 : 0);
            a = g->amp[k] + (a - g->amp[k]) * (eng == ENG_DRUM ? 1 : .5f); amp[k] = a;
            if (eng != ENG_DRUM && !v->gate && a < .0015f && g->amp[k] < .002f) { v->note = -1; v->level = v->fenv = 0; amp[k] = 0; }
        }
        if (!live) { g->amp = splat(0); memset(g->s, 0, sizeof g->s); memset(g->sv, 0, sizeof g->sv); continue; }
        float sh = shape; if (f & ENV_RATIO) sh += p->env_amount * emax * .6f;
        if (f & LFO_RATIO) sh += lfo * .5f;
        sh = fmaxf(0, fminf(1, sh));
        vf L[BLOCK], R[BLOCK]; memset(L, 0, sizeof L); memset(R, 0, sizeof R); const float slow = sinf(s->clock * dt * 4.1f);
        switch (eng) {
        case ENG_TRANCE: swarm(g, hz, p->saws, .02f + .40f * sh * sh, 0, 0, 1.f, L, R); break;
        case ENG_ACID: swarm(g, hz, 1, 0, sh, .5f, .9f, L, R); break;
        case ENG_HOOVER: swarm(g, hz, p->saws > 5 ? 5 : p->saws, .12f, 1, .5f + (.1f + .35f * sh) * slow * .9f, .75f, L, R); break;
        case ENG_REESE: swarm(g, hz, 3, .10f + .9f * sh * sh, 0, 0, 1.1f, L, R); break;
        case ENG_SYNC: for (int c = 0; c < 2; c++) {
                vi d = step_of(hz * splat(c ? 1.004f : .996f)), ph = g->ph[c]; const vf ra = splat(1 + 7 * sh); vf *a = c ? R : L, *b = c ? L : R;
                EACH { ph += d; vf m = tofloat(ph) * splat(1.0f / 4294967296.0f) + splat(.5f), w = vmin(splat(1), (splat(1) - m) * splat(6)), x = m * ra;
                    x = (x - tofloat(toint(x))) * splat(2) - splat(1); x *= w; a[n] += x * splat(.75f); b[n] += x * splat(.3f); }
                g->ph[c] = ph; } break;
        case ENG_STRING: strings(s, gi, hz, .05f + .95f * sqrtf(sh), (.2f + p->decay * 2) * exp2f(sh * 3 - 1.5f), L, R); break;
        case ENG_ORGAN: organ(g, hz, sh, sinf(s->clock * dt * 36), L, R); break;
        case ENG_CHOIR: swarm(g, hz, 5, .13f, 0, 0, 1.f, L, R); formants(g, sh, L, R); break;
        case ENG_FOLD: for (int c = 0; c < 2; c++) {
                vi d = step_of(hz * splat(c ? 1.0025f : .9975f)), ph = g->ph[c]; const vf a = splat(.12f + 1.5f * sh * sh); vf *o = c ? R : L;
                EACH { ph += d; o[n] += sine(cycles(sine(ph) * a + splat(.06f))) * splat(.9f); }
                g->ph[c] = ph; } break;
        case ENG_NOISE: { const vf a = splat(.8f * (1 - sh)); EACH { L[n] += white(&s->rng) * a; R[n] += white(&s->rng) * a; }
                if (sh > .02f) swarm(g, hz, 3, .3f, 0, 0, sh, L, R); } break;
        case ENG_GRAIN: { float z = reso + (f & ENV_FEEDBACK ? p->env_amount * emax * .5f : 0) + (f & LFO_FEEDBACK ? lfo * .4f : 0);
                grains(s, gi, hz, sh, fmaxf(0, fminf(1, z)), L, R); } break;
        case ENG_WAVE: waves(s, gi, hz, sh, L, R); break;
        case ENG_DRUM: drums(s, g, gi, sh, bend, L, R); break;
        }
        if (p->sub > 0 && eng != ENG_DRUM) {
            vi d = step_of(hz * splat(.5f)), ph = g->ph[7]; const vf a = splat(p->sub * .9f);
            EACH { ph += d; vf x = sine(ph); x = clip(x * splat(1.6f)) * a; L[n] += x; R[n] += x; }
            g->ph[7] = ph;
        }
        if (p->noise > 0) { const vf a = splat(p->noise * .5f); EACH { L[n] += white(&s->rng) * a; R[n] += white(&s->rng) * a; } }
        const vf st = splat(1.0f / BLOCK), one = splat(1), dA = (amp - g->amp) * st, pre = splat(.8f);
        for (int k = 0; k < 4; k++) if (g->D[k] == 0) { g->G[k] = G[k]; g->K[k] = K[k]; g->D[k] = D[k]; }
        const vf dG = (G - g->G) * st, dK = (K - g->K) * st, dD = (D - g->D) * st;
        for (int c = 0; c < 2; c++) {
            vf *x = c ? R : L, *o = c ? MR : ML, a = g->amp, q = g->G, kk = g->K, dd = g->D, s1 = g->s[c][0], s2 = g->s[c][1], s3 = g->s[c][2], s4 = g->s[c][3];
            EACH {
                a += dA; q += dG; kk += dK; dd += dD;
                vf z = one - q, S = z * (((s1 * q + s2) * q + s3) * q + s4), in = x[n] * pre * (one + kk * splat(.35f)), u = clip((in - kk * S) * dd * splat(.6f)) * splat(1.6667f), v;
                v = (u - s1) * q; u = v + s1; s1 = u + v; v = (u - s2) * q; u = v + s2; s2 = u + v;
                v = (u - s3) * q; u = v + s3; s3 = u + v; v = (u - s4) * q; u = v + s4; s4 = u + v;
                o[n] += u * a;
            }
            g->s[c][0] = s1; g->s[c][1] = s2; g->s[c][2] = s3; g->s[c][3] = s4;
        }
        g->G = G; g->K = K; g->D = D; g->amp = amp;
    }
    s->ks_pos += BLOCK;
    EACH { Lo[n] = (ML[n][0] + ML[n][1] + ML[n][2] + ML[n][3]) * .3f; Ro[n] = (MR[n][0] + MR[n][1] + MR[n][2] + MR[n][3]) * .3f; }
}
