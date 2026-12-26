/* Last stage before the audio chip: 10 dB louder, with a limiter so chords do not clip.
 * It works one block ahead (0.7 ms), so the gain is already down when a peak arrives. */
#ifndef MASTER_H
#define MASTER_H
#include <math.h>
#include <string.h>
#define MASTER_GAIN 3.16f
#define MASTER_CEIL 0.90f
typedef struct { float L[BLOCK], R[BLOCK], need, gain; int ready; } Master;
static void master(Master *m, float *L, float *R) {
    float pk = 1e-9f; for (int n = 0; n < BLOCK; n++) { pk = fmaxf(pk, fabsf(L[n])); pk = fmaxf(pk, fabsf(R[n])); }
    const float next = fminf(MASTER_GAIN, MASTER_CEIL / pk);
    if (!m->ready) { m->ready = 1; m->need = m->gain = MASTER_GAIN; }
    const float up = m->gain + (MASTER_GAIN - m->gain) * (1 - expf(-BLOCK / (0.15f * SR)));      /* back up in about 150 ms */
    const float g0 = m->gain, g1 = fminf(up, fminf(m->need, next)), st = (g1 - g0) / BLOCK;
    for (int n = 0; n < BLOCK; n++) {
        const float g = g0 + st * (n + 1), l = m->L[n] * g, r = m->R[n] * g; m->L[n] = L[n]; m->R[n] = R[n]; L[n] = l; R[n] = r;
    }
    m->gain = g1; m->need = next;
}
#endif
