/* The two guardar buttons: one alone steps through presets, both held together for a second save. */
#ifndef SAVEKEYS_H
#define SAVEKEYS_H
enum { SK_NONE, SK_NEXT, SK_PREV, SK_SAVE };
typedef struct { int plus, minus, both, done; double since; } SaveKeys;
static inline int save_keys(SaveKeys *k, int plus, int minus, double t) {
    int act = SK_NONE;
    if (plus && minus) {
        if (!k->both) { k->both = 1; k->done = 0; k->since = t; }
        if (!k->done && t - k->since >= 1) { k->done = 1; act = SK_SAVE; }
    } else {
        k->done = 1;                            /* letting one go early cancels */
        if (!k->both && k->plus && !plus) act = SK_NEXT;
        else if (!k->both && k->minus && !minus) act = SK_PREV;
        if (!plus && !minus) k->both = 0;       /* no step until both are released */
        else if (k->both) k->since = 1e18;
    }
    k->plus = plus; k->minus = minus; return act;
}
#endif
