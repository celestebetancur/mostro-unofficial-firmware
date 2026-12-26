/* Notes from the gate and pitch jacks. They reach the audio chip's left and right line inputs (at -12 dB, 0 dB gain).
   Measured twice with the supply on, the same to 20. Gate: empty -11050, 0 V -16680, 5 V -2450. */
#ifndef CVNOTE_H
#define CVNOTE_H
#include <math.h>
#define GATE_0V  -5865.0f       /* the gate's own part of left, see gate_part(): 0 is an empty jack */
#define GATE_1V   2650.0f
#define GATE_ON   1700.0f       /* about 2.9 V */
#define GATE_OFF   900.0f       /* about 2.6 V */
#define PITCH_NOTE 24           /* 0 V plays C1 (MIDI 24), 1 V C2 */
static const float pitch_at[6] = { -15270, -13784, -10921, -7971, -4930, -2047 };      /* 0 to 5 V. The input flattens out towards 0 V */
/* How much of the gate shows up in pitch: measured on six held notes with the gate off and on, .157 to .171, more for higher notes. */
static inline float gate_leak(float right) { return fmaxf(.157f, .158f + 2.95e-6f * (right + 6425)); }
typedef struct { int armed, gate, note, next; double t_gate, t_next; float raw; } CvNote;   /* note -1: silent */
/* Each jack leaks into the other's input. This is right without the gate in it... */
static inline float pitch_part(float left, float right) {
    const float raw = right;                    /* pitch alone moves left by .222, the rest of left is the gate */
    for (int i = 0; i < 3; i++) right = raw - gate_leak(right) * (left + 11738 - .222f * (right + 13784));
    return right;
}
/* ...and left without the pitch. */
static inline float gate_part(float left, float right) { return left + 11738 - .222f * (pitch_part(left, right) + 13784); }
static inline float cv_pitch(float left, float right) {
    right = pitch_part(left, right);
    int i = 0; while (i < 4 && right > pitch_at[i + 1]) i++;
    return PITCH_NOTE + 12 * (i + (right - pitch_at[i]) / (pitch_at[i + 1] - pitch_at[i]));
}
/* Only for showing: volts at each jack. Both empty readings sit where a real voltage could, about 2 V and 1.2 V. */
static inline float gate_volts(float left, float right) { return (gate_part(left, right) - GATE_0V) / GATE_1V; }
static inline float pitch_volts(float left, float right) { return (cv_pitch(left, right) - PITCH_NOTE) / 12; }
static inline int gate_empty(float left, float right) { return fabsf(gate_part(left, right)) < 150; }
static inline int pitch_empty(float left, float right) {
    return fabsf(pitch_part(left, right) + 10250) < 60;
}
/* Call every few ms. Sets *off and *on to a note or -1. When both are set, play *on first, so mono sounds glide. */
static inline void cv_note(CvNote *c, double t, int powered, float left, float right, int *on, int *off) {
    *on = *off = -1;
    if (!powered) { if (c->note >= 0) *off = c->note; *c = (CvNote){ .note = -1 }; return; }
    const float gate = gate_part(left, right);
    if (gate < GATE_OFF) { c->armed = 1; if (c->note >= 0) *off = c->note; c->note = -1; c->gate = 0; return; }
    if (!c->armed) return;                      /* high since power-on: wait until it has been low once */
    if (!c->gate) { if (gate < GATE_ON) return; c->gate = 1; c->t_gate = t; return; }
    const float p = cv_pitch(left, right); int n = (int)lrintf(p); n = n < 0 ? 0 : n > 127 ? 127 : n;
    if (c->note < 0) { if (t - c->t_gate < .003) return; c->raw = right; *on = c->note = c->next = n; return; }    /* pitch often settles just after the gate */
    if (n == c->note || fabsf(p - c->note) < .65f) { c->next = c->note; return; }
    if (n != c->next) { c->next = n; c->t_next = t; return; }
    if (t - c->t_next < .008) return;           /* a new pitch must hold still, or a slow step would play the notes between */
    c->raw = right; *off = c->note; *on = c->note = n;
}
#endif
