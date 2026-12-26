/* MOSTRO panel wiring, matched by moving each control on 2026-12-22. Inputs are active low. */
#ifndef PANEL_H
#define PANEL_H
enum { K_VOLUMEN, K_INDICE, K_RELACION, K_FEEDBACK, K_ENV_CANTIDAD, K_ATAQUE, K_RELAJACION,
       K_LFO_CANTIDAD, K_FRECUENCIA, K_ECO, K_GLISS, KNOBS };
static const struct { signed char adc, mux; } knob_pin[KNOBS] = {      /* mux -1: direct input */
    {2,3}, {4,-1}, {6,-1}, {5,-1}, {2,0}, {2,1}, {2,2}, {2,5}, {2,7}, {2,6}, {2,4} };
enum { B_GUARDAR_MAS, B_GUARDAR_MENOS, B_SUB, B_ENV_RUTA, B_AMP, B_SUSTAIN, B_REC, B_LFO_RUTA, B_TAP,
       B_ESCALA, B_TONO, B_OCT_MENOS, B_OCT_MAS, B_KEY0, BUTTONS = B_KEY0 + 12 };
typedef struct { unsigned char chip, line; } Pin;
static const Pin button_pin[BUTTONS] = {
    {2,2}, {2,3}, {2,4}, {2,5}, {1,13}, {2,25}, {0,7}, {2,6}, {2,15}, {0,11}, {0,10}, {2,17}, {0,9},
    {0,20}, {1,19}, {3,19}, {2,7}, {2,9}, {2,8}, {2,11}, {2,10}, {2,13}, {2,12}, {2,14}, {2,16} };
enum { L_ENV_INDICE, L_ENV_RELACION, L_ENV_FEEDBACK, L_SUB, L_AMP, L_SUSTAIN, L_LOOP,
       L_LFO_AFINACION, L_LFO_FEEDBACK, L_LFO_RELACION, L_LFO_INDICE, LEDS };
static const Pin led_pin[LEDS] = { {1,15}, {1,12}, {1,14}, {1,28}, {1,18}, {1,16}, {0,14}, {0,15}, {1,17}, {0,2}, {0,3} };
/* Rear CV jacks. More voltage reads lower. Measured with the MOSTRO's own supply connected; on USB power alone the CV circuit is off. */
static const signed char cv_adc[3] = { 3, 1, 0 };      /* indice, relacion, feedback */
#define CV_EMPTY 3469           /* nothing plugged in, steady to 2. The same as 1.1 V */
#define CV_STILL 10           /* an empty jack stays this close: its noise is +-7 while the other jacks move */
#define CV_ZERO 3863            /* 0 V */
#define CV_MID 2986             /* 2.5 V: the control stays where its knob is. see with_cv() */
#define CV_DEAD 12
#define CV_SPAN 1724            /* 0 V to 5 V, which reads 2098 to 2111, without the dead part */
static const Pin mux_pin[3] = { {2,22}, {2,24}, {2,23} };
/* Expander output bit for segments a b c d e f g and dot. Digit 0 (left) is port A, 1 is port B. From photos. */
static const unsigned char seg_bit[2][8] = { { 7, 6, 5, 0, 1, 3, 2, 4 }, { 4, 5, 6, 3, 2, 0, 1, 7 } };
#endif
