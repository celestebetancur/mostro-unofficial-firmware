/* Note looper. Time is counted in audio blocks. */
#ifndef LOOPER_H
#define LOOPER_H
enum { LOOP_IDLE, LOOP_REC, LOOP_PLAY };
#define LOOP_MAX 2048
typedef struct { unsigned t; short note, vel; } LoopEvent;
typedef struct { volatile int state; unsigned now, len; int n, next; LoopEvent e[LOOP_MAX]; } Looper;
static inline void loop_press(Looper *l) {      /* record, play, stop */
    if (l->state == LOOP_IDLE) { l->n = 0; l->now = 0; l->state = LOOP_REC; }
    else if (l->state == LOOP_REC && l->n && l->now) { l->len = l->now; l->now = 0; l->next = 0; l->state = LOOP_PLAY; }
    else l->state = LOOP_IDLE;
}
static inline void loop_add(Looper *l, int note, int vel) {
    if (l->state == LOOP_REC && l->n < LOOP_MAX) l->e[l->n++] = (LoopEvent){ l->now, (short)note, (short)vel };
}
static inline int loop_next(Looper *l, LoopEvent *out) {
    if (l->state != LOOP_PLAY || l->next >= l->n || l->e[l->next].t > l->now) return 0;
    *out = l->e[l->next++]; return 1;
}
static inline void loop_tick(Looper *l) {
    if (l->state == LOOP_IDLE) return;
    l->now++;
    if (l->state == LOOP_PLAY && l->now >= l->len) { l->now = 0; l->next = 0; }
}
#endif
