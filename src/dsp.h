/* Vector helpers. */
#ifndef DSP_H
#define DSP_H
#include "synth.h"
#include <math.h>
#include <string.h>
static inline vf splat(float x) { return (vf){x, x, x, x}; }
static inline vf tofloat(vi x) { return __builtin_convertvector(x, vf); }
static inline vi toint(vf x) { return __builtin_convertvector(x, vi); }

/* Phase is a 32-bit integer that wraps once per cycle. Peak error about 3e-4. */
static inline vf sine(vi phase) {
    vf x = tofloat(phase) * splat(1.0f / 2147483648.0f);
    vf ax = (vf)((vi)x & 0x7fffffff);
    vf p = x * (splat(1.0f) - ax), w = (vf)((vi)p & 0x7fffffff);
    return p * (splat(3.14159265f) + w * (splat(3.14159265f) + w * splat(1.1682f)));
}
/* Cycles to phase. Valid for +-128 cycles. */
static inline vi cycles(vf x) { return toint(x * splat(16777216.0f)) << 8; }

static inline vf vabs(vf x) { return (vf)((vi)x & 0x7fffffff); }
static inline vf vpos(vf x) { return (vf)((vi)x & (vi)(x > splat(0))); }        /* max(0, x) */
static inline vf vmin(vf a, vf b) { return a - vpos(a - b); }
static inline vf clip(vf x) {           /* cubic soft limit to +-1 */
    x = vmin(x, splat(1.5f)); x = -vmin(-x, splat(1.5f)); return x - x * x * x * splat(4.0f / 27);
}
static inline float clip1(float x) { x = fmaxf(-1.5f, fminf(1.5f, x)); return x - x * x * x * (4.0f / 27); }
/* Band-limited sawtooth. r is 1 / (phase step on a -1..1 scale). */
static inline vf saw(vi ph, vf r) {
    vf x = tofloat(ph) * splat(1.0f / 2147483648.0f), one = splat(1);
    vf a = vpos(one - (x + one) * r), b = vpos(one - (one - x) * r); return x + a * a - b * b;
}
static inline vf white(vi *g) { *g = *g * 1664525 + 1013904223; return tofloat(*g) * splat(1.0f / 2147483648.0f); }
#endif
