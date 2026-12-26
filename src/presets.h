/* The 300 built-in sounds: slots 0 to 199, and the layers in 300 to 399. They are never overwritten: saving goes to slots 200 to 299. */
#ifndef PRESETS_H
#define PRESETS_H
#include "synth.h"
#define EI ENV_INDEX
#define ER ENV_RATIO
#define EF ENV_FEEDBACK
#define A  ENV_AMP
#define S_ SUSTAIN
typedef struct { const char *name; int octave; Params p; } Factory;   /* octave 0: lowest key is middle C */
#define P(r,i,fb,at,de,ea,lh,la,su,gl,ec,et,fl) { .ratio=r, .index=i, .feedback=fb, .attack=at, .decay=de, .env_amount=ea, \
    .lfo_hz=lh, .lfo_amount=la, .sub=su, .glide=gl, .echo=ec, .echo_time=et, .flags=fl, .volume=0.5f, .level=1, .bpm=138, .steps=16 }
/*         engine  cut   shape reso  att    decay rel  env  echo  rev   flags, then anything extra */
#define V(e,c,sh,q,at,de,re,ea,ec,rv,fl,...) { .engine=ENG_##e, .cut=c, .shape=sh, .reso=q, .attack=at, .decay=de, .release=re, .env_amount=ea, .echo=ec, .reverb=rv, .flags=fl, \
    .ratio=1, .index=1, .lfo_hz=5, .echo_time=.33f, .echo_sync=.75f, .saws=7, .bpm=138, .steps=16, .accent=.5f, .volume=.5f, .level=1, __VA_ARGS__ }
#define LF LFO_INDEX
#define LS LFO_RATIO
#define LP LFO_PITCH
#define LB LFO_FEEDBACK
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
static const Factory factory[] = {
/* Trance: C */
{ "Monstruo",        0, V(TRANCE, .72f,.60f,.25f, .003f,1.2f,.45f,.40f,.45f,.35f, EI|A|S_, .sub=.5f, .drive=.35f, .pump=.45f) },
{ "Himno",           1, V(TRANCE, .80f,.45f,.15f, .004f,.8f, .35f,.30f,.65f,.40f, EI|A|S_|MONO|LP, .glide=.07f, .lfo_amount=.08f, .drive=.3f) },
{ "Estadio",         0, V(TRANCE, .80f,.75f,.10f, .020f,2,   .60f,.20f,.35f,.60f, EI|A|S_, .chord=1, .pump=.9f, .sub=.4f) },
{ "Puerta",          0, V(TRANCE, .68f,.65f,.30f, .200f,3,   .80f,.20f,.50f,.50f, EI|A|S_|LF, .gate=3, .lfo_hz=.12f, .lfo_amount=.5f) },
{ "Cascada",         0, V(TRANCE, .40f,.40f,.35f, .002f,.28f,.25f,.75f,.70f,.45f, EI|A, .arp=ARP_WIDE) },
{ "Arpegio",         0, V(TRANCE, .52f,.25f,.55f, .002f,.18f,.12f,.45f,.45f,.20f, EI|A|LF, .arp=ARP_UPDOWN, .saws=3, .lfo_hz=.1f, .lfo_amount=.4f, .echo_sync=.5f) },
{ "Bajo rodante",   -2, V(TRANCE, .36f,.12f,.20f, .002f,.20f,.06f,.50f,0,   0,    EI|A, .arp=ARP_ROLL, .saws=3, .sub=.7f, .drive=.4f) },
{ "Amanecer",        0, V(TRANCE, .45f,.80f,.10f, 1.6f, 4,   2.5f,.35f,.40f,.90f, EI|A|S_|LF, .lfo_hz=.07f, .lfo_amount=.4f) },
{ "Catedral trance", 0, V(TRANCE, .74f,.85f,.12f, .300f,3,   1.6f,.25f,.55f,.95f, EI|A|S_, .chord=3, .pump=.6f, .sub=.3f, .noise=.05f) },
{ "Punalada",        0, V(TRANCE, .55f,.50f,.30f, .001f,.16f,.12f,.90f,.60f,.35f, EI|A, .chord=2, .drive=.4f, .echo_sync=.75f) },
{ "Euforia",         1, V(TRANCE, .85f,.70f,.20f, .010f,1,   .50f,.25f,.75f,.55f, EI|A|S_|LP, .arp=ARP_UPDOWN, .lfo_amount=.05f, .pump=.5f) },
{ "Tormenta",       -1, V(TRANCE, .40f,.90f,.70f, .005f,2,   .60f,.30f,.50f,.60f, EI|A|S_|LF, .lfo_hz=.25f, .lfo_amount=.9f, .drive=.8f, .gate=6) },
/* Acid: C sharp. Hold a key and the line plays */
{ "Acido",          -2, V(ACID, .30f,0,   .86f, .002f,.32f,.05f,.55f,.35f,.12f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=0, .drive=.45f, .accent=.7f) },
{ "Acido cuadrado", -2, V(ACID, .33f,1,   .82f, .002f,.25f,.05f,.50f,.45f,.12f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=1, .drive=.3f, .accent=.6f) },
{ "Acido frigio",   -2, V(ACID, .36f,0,   .92f, .002f,.45f,.05f,.45f,.25f,.10f, EI|A|S_|MONO|LF, .arp=ARP_ACID, .pattern=2, .drive=.85f, .accent=.8f, .lfo_hz=.06f, .lfo_amount=.4f) },
{ "Goma",           -2, V(ACID, .25f,1,   .55f, .002f,.14f,.05f,.60f,.20f,.05f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=3, .sub=.5f, .accent=.5f) },
{ "Acido estelar",  -1, V(ACID, .34f,0,   .80f, .002f,.20f,.05f,.60f,.80f,.55f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=4, .drive=.15f, .accent=.5f) },
{ "Acido chillon",  -2, V(ACID, .45f,.5f, .97f, .002f,.60f,.05f,.45f,.30f,.15f, EI|A|S_|MONO|LF, .arp=ARP_ACID, .pattern=5, .drive=.7f, .accent=1, .lfo_hz=.2f, .lfo_amount=.5f) },
{ "Acido al azar",  -2, V(ACID, .32f,0,   .88f, .002f,.28f,.05f,.55f,.50f,.20f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=8, .seed=7, .drive=.5f, .accent=.8f) },
{ "Acido libre",    -1, V(ACID, .34f,0,   .88f, .002f,.70f,.10f,.60f,.55f,.25f, EI|A|S_|MONO, .glide=.09f, .drive=.6f) },
{ "Acido lento",    -2, V(ACID, .28f,0,   .93f, .002f,1.4f,.05f,.50f,.60f,.35f, EI|A|S_|MONO|LF, .arp=ARP_ACID, .pattern=0, .bpm=100, .glide=.14f, .accent=.9f, .lfo_hz=.05f, .lfo_amount=.6f) },
{ "Acido acorde",   -1, V(ACID, .38f,.2f, .65f, .002f,.18f,.05f,.55f,.55f,.40f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=6, .chord=1, .accent=.6f, .pump=.6f) },
{ "Acido corto",    -2, V(ACID, .22f,1,   .90f, .002f,.07f,.05f,.75f,.40f,.08f, EI|A|S_|MONO, .arp=ARP_ACID, .pattern=7, .steps=12, .drive=.5f, .accent=1) },
{ "Acido roto",     -2, V(ACID, .40f,.8f, .95f, .002f,.35f,.05f,.40f,.65f,.10f, EI|A|S_|MONO|LS, .arp=ARP_ACID, .pattern=8, .seed=42, .steps=7, .drive=1, .noise=.12f, .lfo_hz=3, .lfo_amount=.7f, .echo_sync=.25f) },
/* Hoover: D */
{ "Hoover",         -1, V(HOOVER, .78f,.60f,.15f, .005f,.8f, .30f,.20f,.35f,.35f, EI|A|S_|MONO, .glide=.12f, .penv=.8f, .sub=.5f, .drive=.3f) },
{ "Alarma",          0, V(HOOVER, .70f,.90f,.50f, .010f,1,   .30f,.20f,.60f,.40f, A|S_|LP|LF|MONO, .lfo_hz=1.15f, .lfo_amount=.95f, .drive=.4f) },
{ "Hoover coral",   -1, V(HOOVER, .66f,.40f,.10f, .040f,2,   .70f,.30f,.45f,.75f, EI|A|S_, .chord=3, .pump=.7f, .penv=.4f) },
{ "Gabber",         -2, V(HOOVER, .55f,.80f,.40f, .002f,.22f,.10f,.60f,.15f,.15f, EI|A, .penv=1, .drive=1, .sub=1, .noise=.15f) },
{ "Sirena",          0, V(HOOVER, .82f,.30f,.35f, .200f,2,   .80f,.20f,.70f,.60f, A|S_|LP|MONO, .glide=.4f, .lfo_hz=.35f, .lfo_amount=1, .penv=.6f) },
{ "Hoover picado",  -1, V(HOOVER, .50f,.70f,.45f, .002f,.13f,.08f,.80f,.50f,.25f, EI|A, .arp=ARP_WIDE, .drive=.5f, .penv=.3f) },
/* Reese: D sharp */
{ "Reese",          -2, V(REESE, .52f,.45f,.20f, .005f,1,   .15f,.20f,0,   .08f, A|S_|MONO, .glide=.06f, .sub=.7f, .drive=.5f) },
{ "Neuro",          -2, V(REESE, .45f,.70f,.70f, .005f,1,   .12f,.20f,.10f,.10f, A|S_|MONO|LF, .lfo_hz=4.6f, .lfo_amount=.75f, .drive=.9f, .sub=.5f) },
{ "Sub profundo",   -2, V(REESE, .26f,.10f,.05f, .008f,1.2f,.20f,.30f,0,   0,    EI|A|S_|MONO, .sub=1) },
{ "Enjambre",        0, V(REESE, .72f,1,   .30f, .400f,2,   1.2f,.20f,.55f,.70f, A|S_|LF, .lfo_hz=.3f, .lfo_amount=.6f) },
{ "Reese rodante",  -2, V(REESE, .38f,.60f,.30f, .002f,.18f,.06f,.55f,.15f,.10f, EI|A, .arp=ARP_ROLL, .drive=.6f, .sub=.8f) },
{ "Niebla",          0, V(REESE, .50f,.30f,.10f, 1.5f, 4,   3,   .20f,.65f,1,    A|S_|LF|LS, .lfo_hz=.09f, .lfo_amount=.5f, .chord=6) },
/* Sync: E */
{ "Garra",           0, V(SYNC, .85f,.15f,.10f, .002f,.50f,.20f,1,   .50f,.25f, ER|A|S_|MONO, .glide=.03f, .drive=.4f) },
{ "Solista sync",    1, V(SYNC, .80f,.45f,.15f, .006f,1,   .30f,.30f,.70f,.45f, ER|A|S_|MONO|LP, .glide=.10f, .lfo_hz=5.5f, .lfo_amount=.12f) },
{ "Laser sync",      1, V(SYNC, .90f,.60f,.30f, .001f,.25f,.25f,1,   .75f,.30f, EI|ER|A, .penv=-1, .echo_sync=.25f) },
{ "Barrido",        -1, V(SYNC, .75f,.50f,.35f, .010f,2,   .50f,.20f,.40f,.40f, A|S_|LS, .lfo_hz=.18f, .lfo_amount=1, .gate=5, .sub=.4f) },
{ "Sync picado",     0, V(SYNC, .70f,.30f,.25f, .001f,.12f,.08f,.80f,.55f,.20f, ER|A, .arp=ARP_UP, .drive=.3f, .echo_sync=.75f) },
{ "Bajo sync",      -2, V(SYNC, .50f,.10f,.35f, .002f,.30f,.10f,.75f,0,   .05f, EI|ER|A|S_|MONO, .glide=.05f, .sub=.8f, .drive=.6f) },
/* Strings: F */
{ "Guitarra",       -1, V(STRING, .80f,.55f,.05f, .001f,1.2f,.25f,.20f,.15f,.25f, A|S_, .echo_sync=.5f) },
{ "Arpa",            0, V(STRING, .85f,.75f,0,    .001f,2,   1.5f,.20f,.60f,.65f, A|S_, .arp=ARP_WIDE) },
{ "Cuerda metalica",-1, V(STRING, .95f,1,   .20f, .001f,4,   .40f,.40f,.30f,.35f, A|S_|LF, .drive=.9f, .lfo_hz=.4f, .lfo_amount=.3f) },
{ "Apagada",         0, V(STRING, .55f,.10f,.40f, .001f,.05f,.08f,.40f,.75f,.15f, EI|A|S_, .echo_sync=.75f) },
{ "Sitar",           0, V(STRING, 1,   .90f,.35f, .001f,3,   .60f,.60f,.45f,.40f, EF|A|S_|LP|MONO, .glide=.08f, .lfo_hz=6, .lfo_amount=.10f, .drive=.6f) },
/* Organ: F sharp */
{ "Catedral",       -1, V(ORGAN, .85f,1,   0,    .030f,1,   .50f,.20f,.10f,1,    A|S_, .sub=.3f) },
{ "Organo house",    0, V(ORGAN, .60f,.45f,.10f, .001f,.16f,.08f,.50f,.25f,.12f, EI|A, .drive=.3f, .echo_sync=.5f) },
{ "Gospel",          0, V(ORGAN, .80f,.50f,0,    .004f,1,   .06f,.20f,0,   .25f, A|S_|LP, .lfo_hz=6.4f, .lfo_amount=.10f, .drive=.55f) },
{ "Organo de tubo",  0, V(ORGAN, .50f,0,   .10f, .060f,1,   .20f,.20f,.50f,.50f, A|S_, .arp=ARP_UP, .bpm=120) },
{ "Organo infernal",-2, V(ORGAN, .95f,.80f,.45f, .010f,2,   .40f,.30f,.35f,.80f, A|S_|LF, .lfo_hz=.4f, .lfo_amount=.4f, .drive=1, .chord=7) },
/* Choir: G */
{ "Coro",            0, V(CHOIR, .75f,0,   0,    .250f,2,   .80f,.20f,.25f,.75f, A|S_|LP, .lfo_hz=4.8f, .lfo_amount=.05f) },
{ "Angeles",         1, V(CHOIR, .82f,.85f,0,    1.2f, 3,   2.5f,.20f,.45f,1,    A|S_|LS, .lfo_hz=.11f, .lfo_amount=.35f, .chord=3) },
{ "Robot",          -1, V(CHOIR, .80f,.50f,.10f, .003f,.5f, .10f,.20f,.30f,.15f, A|S_|LS|MONO, .lfo_hz=3.45f, .lfo_amount=1, .drive=.8f, .gate=4) },
{ "Voz solista",     0, V(CHOIR, .78f,.25f,.10f, .050f,.6f, .30f,.70f,.65f,.45f, ER|A|S_|MONO|LP, .glide=.14f, .lfo_hz=5.6f, .lfo_amount=.14f) },
{ "Monjes",         -2, V(CHOIR, .62f,.75f,0,    .400f,3,   1.5f,.20f,.20f,1,    A|S_|LS, .lfo_hz=.08f, .lfo_amount=.25f, .chord=3, .sub=.3f) },
{ "Coro picado",     0, V(CHOIR, .85f,.10f,.10f, .002f,.12f,.10f,.60f,.70f,.45f, ER|A, .arp=ARP_RANDOM, .echo_sync=.75f) },
/* Fold: G sharp */
{ "Pliegue",         0, V(FOLD, .75f,.35f,.15f, .003f,.7f, .30f,.70f,.45f,.30f, ER|A|S_) },
{ "Motor",          -2, V(FOLD, .60f,.70f,.30f, .010f,1,   .20f,.20f,0,   .10f, A|S_|LS|MONO, .lfo_hz=9.2f, .lfo_amount=.5f, .drive=.7f, .sub=.6f) },
{ "Metal liquido",   0, V(FOLD, .90f,.90f,.10f, .001f,.45f,.45f,-1,  .60f,.45f, ER|A) },
{ "Fantasma",        1, V(FOLD, .55f,.20f,.60f, 1.0f, 3,   2,   .20f,.70f,.90f, A|S_|LS|LF, .lfo_hz=.17f, .lfo_amount=.6f, .noise=.06f) },
{ "Campana rota",    1, V(FOLD, .95f,.75f,.20f, .001f,1.6f,1.2f,.60f,.65f,.70f, EI|ER|A, .penv=.15f, .echo_sync=1.5f) },
/* Noise: A */
{ "Subida",          0, V(NOISE, .25f,.35f,.55f, 7,    3,   .60f,1,   .40f,.60f, EI|A|S_, .penv=.4f) },
{ "Olas",            0, V(NOISE, .45f,0,   .05f, 1.5f, 3,   2,   .20f,0,   .60f, A|S_|LF, .lfo_hz=.13f, .lfo_amount=.8f) },
{ "Silbido",         0, V(NOISE, .55f,0,   1,    .150f,2,   .60f,.20f,.50f,.70f, A|S_|LF, .lfo_hz=.3f, .lfo_amount=.12f) },
{ "Impacto",        -1, V(NOISE, .35f,.20f,.30f, .001f,1.8f,1.8f,.80f,.50f,1,    EI|A, .penv=-1, .sub=1, .drive=.6f) },
{ "Caida",           0, V(NOISE, .85f,.45f,.45f, .010f,5,   3,   .60f,.55f,.80f, EI|A|S_|LS, .penv=-1, .lfo_hz=.1f, .lfo_amount=.5f, .pump=.8f) },
/* Drums: A sharp. shape is tuning, decay is length */
{ "Bateria trance",  0, V(DRUM, .95f,.40f,0,    .001f,.45f,.10f,0,   0,   .08f, A, .drive=.25f) },
{ "Bateria grave",   0, V(DRUM, .75f,.28f,.10f, .001f,1,   .10f,0,   0,   .20f, A, .drive=.45f) },
{ "Industrial",      0, V(DRUM, .80f,.35f,.45f, .001f,.40f,.10f,0,   .20f,.35f, A, .drive=1, .echo_sync=.5f) },
{ "Cajita",          0, V(DRUM, 1,   .85f,0,    .001f,.10f,.10f,0,   .45f,.10f, A, .echo_sync=.75f) },
{ "Bateria 8 bits",  0, V(DRUM, .60f,.65f,.60f, .001f,.25f,.10f,0,   .10f,0,    A, .drive=.7f, .noise=.05f) },
{ "Bateria cueva",   0, V(DRUM, .70f,.20f,.20f, .001f,1.4f,.10f,0,   .55f,1,    A, .echo_sync=1.5f) },
/* FM: B */
/*                        ratio index fb    att    decay env  lfoHz amt  sub  glide echo time  flags */
{ "Campana",         0, P(3.5f,  4,  0,    .002f, 5,    .9f, 5,    0,   0,   0,    .25f,.40f, EI|A) },
{ "Bajo",           -2, P(1,     3.5f,.3f, .002f, .35f, 1,   5,    0,   .8f, .02f, 0,   .30f, EI|A|MONO) },
{ "Piano electrico", 0, P(1,     1.7f,.05f,.002f, 2.2f, .9f, 5,    0,   0,   0,    .10f,.30f, EI|A) },
{ "Organo",          0, P(2,     1.1f,0,   .002f, .10f, 0,   6.2f, .06f,.9f, 0,    0,   .30f, LFO_PITCH|S_) },
{ "Nube",            0, P(1.005f,1.5f,.1f, 1.8f,  3,    .5f, .15f, .7f, .4f, 0,    .60f,.60f, A|S_|LFO_INDEX) },
{ "Metales",         0, P(1,     4,  .15f, .12f,  .40f, .8f, 5,    0,   0,   0,    .10f,.25f, EI|A|S_) },
{ "Cuerda pulsada",  0, P(3,     3,  .1f,  .002f, .18f, 1,   5,    0,   0,   0,    .40f,.25f, EI|A) },
{ "Flauta",          1, P(1,     .3f,0,    .09f,  .15f, .3f, 5.2f, .10f,0,   0,    .15f,.35f, EI|A|S_|LFO_PITCH) },
{ "Clarinete",       0, P(2,     1.7f,0,   .05f,  .12f, .4f, 5,    0,   0,   0,    0,   .30f, EI|A|S_) },
{ "Solista",         1, P(1,     2.5f,.4f, .004f, .20f, .3f, 5.5f, .12f,0,   .12f, .35f,.33f, EI|A|S_|MONO|LFO_PITCH) },
{ "Platillo volador",1, P(1.5f,  5,  0,    .30f,  1.5f, .3f, .45f, 1,   0,   0,    .55f,.50f, A|S_|LFO_RATIO) },
{ "Gong",           -2, P(1.41f, 7,  .1f,  .010f, 8,    .8f, 5,    0,   0,   0,    .20f,.60f, EI|A) },
{ "Viento",          0, P(7.13f, 9,  1,    1.2f,  2,    .2f, .2f,  .6f, 0,   0,    .30f,.50f, A|S_|LFO_INDEX) },
{ "Tambor",         -1, P(.71f,  9,  .9f,  .001f, .25f, 1,   5,    0,   1,   0,    .10f,.09f, EI|EF|A) },
{ "Lata",            2, P(7.77f, 10, 1,    .001f, .06f, .3f, 5,    0,   0,   0,    .15f,.12f, EI|A) },
{ "Laser",           1, P(5,     8,  0,    .001f, .30f, 1,   5,    0,   0,   0,    .50f,.18f, EI|ER|A) },
{ "Marimba",         0, P(4,     1.2f,0,   .001f, .28f, 1,   5,    0,   .3f, 0,    0,   .30f, EI|A) },
{ "Caja de musica",  2, P(7,     1.2f,0,   .001f, 1.4f, .9f, 5,    0,   0,   0,    .30f,.30f, EI|A) },
{ "Wub",            -2, P(1,     6,  .2f,  .003f, .10f, 0,   3,    .97f,.6f, .05f, 0,   .30f, S_|MONO|LFO_INDEX|LFO_SYNC) },
{ "Cristal",         1, P(5.02f, .8f,0,    .60f,  2.5f, .8f, 4,    .3f, 0,   0,    .50f,.45f, EI|A|S_|LFO_INDEX) },
{ "Dron",           -2, P(.5f,   3,  .3f,  2,     5,    .4f, .08f, .9f, .7f, 0,    .40f,.90f, EI|A|S_|LFO_FEEDBACK) },
{ "Helicoptero",    -2, P(.51f,  9,  .9f,  .20f,  .60f, .1f, 11,   1,   0,   0,    0,   .30f, A|S_|LFO_FEEDBACK|LFO_INDEX) },
{ "Acido FM",       -1, P(1,     8,  .45f, .001f, .22f, 1,   5,    0,   0,   .06f, .30f,.19f, EI|EF|MONO) },
{ "Lluvia",          1, P(2.76f, 2.2f,0,   .001f, .5f,  .6f, .7f,  .5f, 0,   0,    .90f,.42f, EI|A|LFO_RATIO) },
{ "Trompeta espacial",0,P(1,     5,  .25f, .05f,  .6f,  .7f, 5.4f, .06f,0,   .08f, .45f,.38f, EI|A|S_|MONO|LFO_PITCH) },
{ "Madera hueca",   -1, P(2.5f,  3,  .15f, .001f, .12f, 1,   5,    0,   .5f, 0,    .35f,.22f, EI|ER|A) },
/* Bank 1. Granular: table is the sound, accent how often a grain jumps an octave, shape the place, reso the grain size */
{ "Nube coral", 0, V(GRAIN, .8f,.1f,.7f,.8f,3,2.5f,.2f,.45f,.85f, A|S_|LS, .table=0, .spray=.5f, .dens=.7f, .accent=0, .lfo_hz=.06f,.lfo_amount=.6f) },
{ "Vocales", 0, V(GRAIN, .9f,0,.55f,.05f,1.2f,.4f,1,.35f,.35f, ER|A|S_, .table=0, .spray=.05f, .dens=.8f, .accent=0) },
{ "Coro congelado", 0, V(GRAIN, .72f,.42f,.6f,.3f,3,2,.2f,.3f,.9f, A|S_, .table=0, .spray=0, .dens=1, .accent=0, .chord=3) },
{ "Brillo coral", 1, V(GRAIN, .95f,.3f,.45f,.5f,3,2.5f,.2f,.6f,1, A|S_|LS, .table=0, .spray=.6f, .dens=.6f, .accent=.8f, .lfo_hz=.1f,.lfo_amount=.4f) },
{ "Tartamudo", 0, V(GRAIN, .88f,.55f,.2f,.003f,.4f,.15f,.5f,.55f,.2f, ER|A|S_, .table=0, .spray=.1f, .dens=0, .accent=0, .gate=5) },
{ "Orquesta", 0, V(GRAIN, .82f,.45f,.8f,.35f,3,1.2f,.2f,.2f,.75f, A|S_, .table=1, .spray=.4f, .dens=.9f, .accent=0, .sub=.2f) },
{ "Cuerdas de hielo", 1, V(GRAIN, .9f,.7f,.35f,1,4,3,.2f,.65f,1, A|S_|LF, .table=1, .spray=.7f, .dens=.6f, .accent=.5f, .lfo_hz=.2f,.lfo_amount=.3f) },
{ "Marea", -1, V(GRAIN, .45f,.2f,.9f,1.5f,4,3,.3f,.35f,.8f, EI|A|S_|LS|LF, .table=1, .spray=.3f, .dens=.8f, .accent=0, .lfo_hz=.07f,.lfo_amount=.8f,.pump=.5f) },
{ "Cuerda trance", 0, V(GRAIN, .78f,.5f,.5f,.01f,1,.4f,.3f,.6f,.55f, EI|A|S_, .table=1, .spray=.2f, .dens=.8f, .accent=.2f, .pump=1,.chord=1) },
{ "Pizzicato nube", 0, V(GRAIN, .65f,.4f,.25f,.001f,.14f,.1f,.8f,.65f,.45f, EI|A, .table=1, .spray=.3f, .dens=.4f, .accent=0, .arp=ARP_UPDOWN) },
{ "Campanario", 0, V(GRAIN, .9f,.02f,.85f,.002f,4,3,.2f,.4f,.9f, A, .table=2, .spray=.2f, .dens=.7f, .accent=0) },
{ "Polvo de estrellas", 1, V(GRAIN, 1,.5f,.25f,.4f,3,3,.2f,.75f,1, A|S_, .table=2, .spray=1, .dens=.5f, .accent=.7f) },
{ "Gamelan", 0, V(GRAIN, .85f,.3f,.4f,.001f,.6f,.5f,.5f,.5f,.5f, EI|A, .table=2, .spray=.6f, .dens=.3f, .accent=0, .arp=ARP_RANDOM) },
{ "Campanas al reves", 0, V(GRAIN, .8f,.95f,.75f,1.2f,2,1,.4f,.55f,.8f, EI|A|S_|LS, .table=2, .spray=.1f, .dens=.9f, .accent=0, .lfo_hz=.09f,.lfo_amount=.9f) },
{ "Reloj", 1, V(GRAIN, .92f,.32f,.15f,.001f,.08f,.06f,.3f,.7f,.3f, A, .table=2, .spray=0, .dens=.1f, .accent=0, .arp=ARP_UP,.echo_sync=.5f) },
{ "Koto disperso", 0, V(GRAIN, .88f,.4f,.4f,.002f,2,1,.2f,.5f,.45f, A|S_, .table=3, .spray=.9f, .dens=.4f, .accent=0) },
{ "Arpa rota", 0, V(GRAIN, .95f,.6f,.3f,.001f,1.2f,.8f,.4f,.65f,.6f, EI|A, .table=3, .spray=.7f, .dens=.2f, .accent=.3f, .arp=ARP_WIDE) },
{ "Banjo cuantico", 0, V(GRAIN, .9f,.15f,.12f,.001f,.5f,.2f,.8f,.3f,.2f, ER|A|S_, .table=3, .spray=.15f, .dens=.6f, .accent=0) },
{ "Mandolina", 0, V(GRAIN, .95f,.05f,.22f,.05f,2,.5f,.2f,.35f,.4f, A|S_, .table=3, .spray=.25f, .dens=.1f, .accent=0) },
{ "Telarana", 1, V(GRAIN, .6f,.5f,.1f,.8f,3,2,.2f,.6f,.9f, A|S_|LF, .table=3, .spray=1, .dens=.9f, .accent=.5f, .lfo_hz=.4f,.lfo_amount=.5f) },
{ "Aliento", 0, V(GRAIN, .75f,.4f,.8f,.4f,2,1,.2f,.3f,.7f, A|S_, .table=4, .spray=.4f, .dens=.9f, .accent=0) },
{ "Quena", 1, V(GRAIN, .8f,.6f,.55f,.06f,1,.3f,.2f,.5f,.55f, A|S_|MONO|LP, .table=4, .spray=.15f, .dens=.8f, .accent=0, .glide=.09f,.lfo_hz=5.2f,.lfo_amount=.12f) },
{ "Bosque", 0, V(GRAIN, .65f,.3f,.65f,2,4,4,.2f,.5f,1, A|S_|LF, .table=4, .spray=.8f, .dens=.5f, .accent=.6f, .lfo_hz=.1f,.lfo_amount=.6f) },
{ "Respirador", -1, V(GRAIN, .5f,.5f,.95f,.5f,2,1,.3f,.2f,.6f, A|S_|LF, .table=4, .spray=.2f, .dens=1, .accent=0, .lfo_hz=.28f,.lfo_amount=1) },
{ "Viento solar", 0, V(GRAIN, .85f,.5f,.05f,1,3,3,.2f,.65f,.95f, A|S_|LB, .table=4, .spray=1, .dens=1, .accent=.3f, .lfo_hz=.15f,.lfo_amount=1) },
{ "Gotas", 0, V(GRAIN, .95f,.5f,.3f,.01f,3,2,.2f,.6f,.7f, A|S_, .table=5, .spray=.8f, .dens=.2f, .accent=0) },
{ "Cueva", -1, V(GRAIN, .7f,.3f,.7f,.3f,4,4,.2f,.7f,1, A|S_, .table=5, .spray=.6f, .dens=.4f, .accent=0, .echo_sync=1.5f) },
{ "Burbujas", 1, V(GRAIN, .9f,.2f,.12f,.002f,.3f,.2f,.6f,.45f,.3f, ER|A, .table=5, .spray=.3f, .dens=.3f, .accent=.4f, .arp=ARP_RANDOM) },
{ "Lluvia de vidrio", 1, V(GRAIN, 1,.5f,.15f,.6f,3,2.5f,.2f,.7f,1, A|S_, .table=5, .spray=1, .dens=1, .accent=.6f) },
{ "Submarino", -2, V(GRAIN, .45f,.6f,.85f,1,4,3,.3f,.55f,.9f, EI|A|S_|LS, .table=5, .spray=.4f, .dens=.8f, .accent=0, .lfo_hz=.05f,.lfo_amount=.7f,.sub=.4f) },
{ "Ritmo roto", 0, V(GRAIN, .95f,0,.75f,.001f,2,.1f,.2f,.2f,.1f, A|S_|LS, .table=6, .spray=.1f, .dens=.2f, .accent=0, .lfo_hz=.5f,.lfo_amount=1,.drive=.4f) },
{ "Glitch", 0, V(GRAIN, .95f,.5f,.18f,.001f,1,.1f,.2f,.4f,.15f, A|S_, .table=6, .spray=1, .dens=0, .accent=.3f, .drive=.6f,.gate=7) },
{ "Maquina", 0, V(GRAIN, .8f,.02f,.32f,.001f,1,.1f,.2f,.15f,.25f, A|S_|MONO, .table=6, .spray=0, .dens=.3f, .accent=0, .drive=.9f,.glide=.05f) },
{ "Granizo", 1, V(GRAIN, .9f,.4f,.03f,.02f,1,.5f,.2f,.45f,.4f, A|S_, .table=6, .spray=.9f, .dens=.7f, .accent=0) },
{ "Trituradora", -1, V(GRAIN, .6f,.5f,.1f,.005f,1,.2f,.4f,.1f,.2f, EI|A|S_|LF, .table=6, .spray=.5f, .dens=.9f, .accent=0, .lfo_hz=6,.lfo_amount=.6f,.drive=1,.sub=.6f) },
{ "Radio perdida", 0, V(GRAIN, .75f,.3f,.55f,.02f,2,.4f,.2f,.45f,.4f, A|S_|LS, .table=7, .spray=.3f, .dens=.3f, .accent=0, .lfo_hz=.2f,.lfo_amount=.8f) },
{ "Marciano", 0, V(GRAIN, .88f,.1f,.3f,.005f,.6f,.2f,.8f,.4f,.25f, ER|A|S_|LP, .table=7, .spray=.1f, .dens=.5f, .accent=0, .lfo_hz=7,.lfo_amount=.3f) },
{ "Multitud", 0, V(GRAIN, .8f,.5f,.6f,.5f,3,2,.2f,.25f,.9f, A|S_, .table=7, .spray=1, .dens=1, .accent=.2f) },
{ "Conversacion", -1, V(GRAIN, .9f,.5f,.6f,.01f,3,.3f,.2f,.3f,.3f, A|S_, .table=7, .spray=.7f, .dens=0, .accent=0) },
{ "Vocoder acido", -1, V(GRAIN, .35f,.4f,.25f,.002f,.25f,.1f,.9f,.45f,.2f, EI|ER|A|S_, .table=7, .spray=.05f, .dens=.7f, .accent=0, .arp=ARP_ROLL,.drive=.7f) },
{ "Espejo", 0, V(GRAIN, .9f,.5f,.6f,.05f,2,1,.2f,.4f,.5f, A|S_, .table=8, .spray=.3f, .dens=.6f, .accent=0) },
{ "Espejo roto", 0, V(GRAIN, .95f,.5f,.2f,.01f,2,1,.2f,.65f,.6f, A|S_, .table=8, .spray=1, .dens=.3f, .accent=.4f) },
{ "Espejo lento", -1, V(GRAIN, .8f,.1f,.95f,.8f,3,3,.2f,.45f,.9f, A|S_|LS, .table=8, .spray=.05f, .dens=1, .accent=0, .lfo_hz=.05f,.lfo_amount=1) },
{ "Zumbido", -1, V(GRAIN, .7f,.7f,0,.02f,1,.3f,.4f,.2f,.2f, A|S_|LS, .table=0, .spray=0, .dens=1, .accent=0, .lfo_hz=.7f,.lfo_amount=.6f,.drive=.5f) },
{ "Enjambre metalico", 0, V(GRAIN, .9f,.2f,0,.1f,2,.8f,.3f,.35f,.5f, A|S_|LB, .table=2, .spray=.4f, .dens=1, .accent=0, .lfo_hz=.3f,.lfo_amount=.8f,.drive=.3f) },
{ "Bajo granular", -2, V(GRAIN, .35f,.5f,.3f,.003f,.3f,.1f,.7f,0,.05f, EI|A|S_|MONO, .table=1, .spray=.05f, .dens=.8f, .accent=0, .sub=.9f,.drive=.5f,.glide=.03f) },
{ "Bombeo", -1, V(GRAIN, .75f,.6f,.65f,.05f,2,.8f,.2f,.35f,.6f, A|S_, .table=0, .spray=.4f, .dens=.9f, .accent=.2f, .pump=1,.gate=3,.chord=6) },
{ "Galaxia", 0, V(GRAIN, .8f,.4f,.9f,2.5f,5,5,.2f,.8f,1, A|S_|LS, .table=2, .spray=.8f, .dens=.9f, .accent=1, .lfo_hz=.04f,.lfo_amount=.7f,.chord=3) },
{ "Acordeon fantasma", 0, V(GRAIN, .85f,.9f,.12f,.08f,1,.3f,.2f,.25f,.45f, A|S_|LP, .table=1, .spray=.1f, .dens=.5f, .accent=0, .lfo_hz=5.8f,.lfo_amount=.08f,.chord=2) },
{ "Agujero negro", -2, V(GRAIN, .55f,.1f,1,3,6,5,.4f,.7f,1, EI|A|S_|LS|LF, .table=4, .spray=.9f, .dens=1, .accent=0, .lfo_hz=.03f,.lfo_amount=1,.sub=.7f,.drive=.4f) },
/* Wavetable: accent is detune, shape the place in the table */
{ "Onda clasica", 0, V(WAVE, .8f,.5f,.15f,.01f,1,.4f,.3f,.35f,.35f, EI|A|S_, .table=0, .accent=.4f) },
{ "Metamorfosis", 0, V(WAVE, .9f,.5f,.1f,.3f,3,1.5f,.2f,.45f,.6f, A|S_|LS, .table=0, .accent=.5f, .lfo_hz=.12f,.lfo_amount=1) },
{ "Bajo redondo", -2, V(WAVE, .4f,.15f,.2f,.003f,.4f,.1f,.6f,0,.05f, EI|A|S_|MONO, .table=0, .accent=0, .sub=.6f,.glide=.04f) },
{ "Seda", 0, V(WAVE, .55f,.25f,.05f,.8f,3,2,.2f,.4f,.8f, A|S_, .table=0, .accent=.7f, .chord=6) },
{ "Ping", 1, V(WAVE, .75f,.05f,.1f,.001f,.2f,.2f,.7f,.75f,.4f, EI|A, .table=0, .accent=0, .arp=ARP_WIDE) },
{ "Cuadrada retro", 0, V(WAVE, .95f,1,0,.001f,.3f,.05f,.2f,.3f,0, A|S_, .table=0, .accent=0, .arp=ARP_UP) },
{ "Pulso ancho", 0, V(WAVE, .75f,.4f,.2f,.02f,1.5f,.6f,.3f,.4f,.45f, EI|A|S_|LS, .table=1, .accent=.5f, .lfo_hz=.4f,.lfo_amount=.7f) },
{ "Clavecin", 0, V(WAVE, .95f,.85f,0,.001f,.7f,.15f,.3f,.15f,.3f, EI|A, .table=1, .accent=.1f) },
{ "Bajo PWM", -2, V(WAVE, .42f,.2f,.3f,.003f,.5f,.12f,.55f,.05f,.05f, EI|A|S_|MONO|LS, .table=1, .accent=.4f, .lfo_hz=.6f,.lfo_amount=.5f,.sub=.7f,.drive=.4f) },
{ "Himno PWM", 0, V(WAVE, .85f,.6f,.1f,.01f,1.5f,.5f,.3f,.6f,.55f, EI|A|S_, .table=1, .accent=.9f, .chord=1,.pump=.8f) },
{ "Junco", 1, V(WAVE, .7f,1,.25f,.05f,.6f,.2f,.3f,.35f,.35f, A|S_|MONO|LP, .table=1, .accent=0, .glide=.05f,.lfo_hz=5,.lfo_amount=.1f) },
{ "Neon", 0, V(WAVE, .6f,.5f,.45f,.002f,.2f,.15f,.6f,.65f,.35f, EI|A, .table=1, .accent=.6f, .arp=ARP_UPDOWN,.echo_sync=.75f) },
{ "Garganta", -1, V(WAVE, .8f,.4f,.15f,.01f,1,.3f,.6f,.25f,.3f, ER|A|S_, .table=2, .accent=.2f) },
{ "Habla", -1, V(WAVE, .9f,.5f,.1f,.003f,.6f,.1f,.2f,.3f,.15f, A|S_|LS|MONO, .table=2, .accent=0, .lfo_hz=2.3f,.lfo_amount=1,.glide=.06f) },
{ "Coro digital", 0, V(WAVE, .85f,.1f,0,.5f,3,1.8f,.2f,.4f,.9f, A|S_|LS, .table=2, .accent=1, .lfo_hz=.1f,.lfo_amount=.4f) },
{ "Wah", -1, V(WAVE, .7f,0,.3f,.002f,.35f,.12f,1,.4f,.2f, EI|ER|A|S_, .table=2, .accent=.3f, .drive=.4f) },
{ "Opera", 1, V(WAVE, .9f,.25f,0,.15f,1,.6f,.2f,.45f,.8f, A|S_|LP|MONO, .table=2, .accent=.5f, .glide=.1f,.lfo_hz=5.6f,.lfo_amount=.18f) },
{ "Dubstep", -2, V(WAVE, .75f,.4f,.4f,.003f,1,.1f,.2f,.05f,.05f, A|S_|LS|LF|MONO, .table=2, .accent=.4f, .lfo_hz=4.6f,.lfo_amount=1,.drive=.9f,.sub=.8f) },
{ "Filo", 0, V(WAVE, .9f,.2f,.1f,.002f,.5f,.2f,.8f,.45f,.3f, ER|A|S_, .table=3, .accent=.3f, .drive=.3f) },
{ "Solista afilado", 1, V(WAVE, .85f,.6f,.15f,.005f,1,.3f,.3f,.65f,.45f, A|S_|MONO|LP, .table=3, .accent=.5f, .glide=.08f,.lfo_hz=5.5f,.lfo_amount=.12f) },
{ "Sierra electrica", -1, V(WAVE, .8f,.9f,.3f,.01f,1,.2f,.2f,.1f,.15f, A|S_|LS, .table=3, .accent=.8f, .lfo_hz=8,.lfo_amount=.4f,.drive=1) },
{ "Ascenso", 0, V(WAVE, .7f,.05f,.3f,4,3,.8f,1,.45f,.6f, EI|ER|A|S_, .table=3, .accent=.7f) },
{ "Rayo", 1, V(WAVE, 1,.7f,.2f,.001f,.22f,.2f,1,.7f,.4f, ER|A, .table=3, .accent=.2f, .penv=-1,.echo_sync=.25f) },
{ "Bajo cortante", -2, V(WAVE, .45f,.3f,.4f,.002f,.25f,.1f,.7f,.05f,.05f, EI|ER|A, .table=3, .accent=.3f, .arp=ARP_ROLL,.drive=.6f,.sub=.7f) },
{ "Campana digital", 0, V(WAVE, .95f,.4f,0,.001f,3,2,.8f,.4f,.6f, ER|A, .table=4, .accent=.1f) },
{ "Piano de cristal", 0, V(WAVE, .85f,.15f,0,.002f,1.6f,.5f,.5f,.25f,.4f, ER|A, .table=4, .accent=.2f) },
{ "Bajo FM ancho", -2, V(WAVE, .6f,.25f,.15f,.002f,.3f,.1f,.8f,0,.05f, ER|A|S_|MONO, .table=4, .accent=.6f, .sub=.5f,.drive=.3f) },
{ "Metal pesado", -1, V(WAVE, .8f,.9f,.3f,.003f,1,.3f,.3f,.2f,.25f, A|S_|LS, .table=4, .accent=.7f, .lfo_hz=.2f,.lfo_amount=.3f,.drive=1) },
{ "Aurora", 0, V(WAVE, .7f,.3f,.05f,1.5f,4,3.5f,.2f,.6f,1, A|S_|LS|LF, .table=4, .accent=.8f, .lfo_hz=.06f,.lfo_amount=.7f) },
{ "Marimba lunar", 0, V(WAVE, .8f,.1f,.1f,.001f,.18f,.25f,.9f,.65f,.55f, ER|A, .table=4, .accent=0, .arp=ARP_RANDOM,.echo_sync=.75f) },
{ "Digital 86", 0, V(WAVE, .9f,0,0,.005f,2,.6f,.6f,.3f,.45f, ER|A|S_, .table=5, .accent=.3f) },
{ "Pantalla azul", 0, V(WAVE, 1,.5f,0,.001f,.15f,.05f,.2f,.35f,.1f, A|LS, .table=5, .accent=0, .arp=ARP_RANDOM,.lfo_hz=7,.lfo_amount=1) },
{ "Ciudad de noche", 0, V(WAVE, .6f,.4f,.15f,.6f,3,2,.3f,.5f,.85f, EI|A|S_|LS, .table=5, .accent=.8f, .lfo_hz=.08f,.lfo_amount=.8f,.chord=6) },
{ "Vidrio soplado", 1, V(WAVE, .9f,.8f,0,.08f,1.5f,1.2f,.4f,.55f,.7f, ER|A, .table=5, .accent=.4f) },
{ "Secuencia", 0, V(WAVE, .55f,.6f,.5f,.001f,.12f,.08f,.8f,.6f,.25f, EI|A|LS, .table=5, .accent=.2f, .arp=ARP_UP,.lfo_hz=.1f,.lfo_amount=.9f) },
{ "Bajo digital", -2, V(WAVE, .55f,.3f,.3f,.002f,.35f,.1f,.7f,.05f,.05f, EI|ER|A|S_|MONO, .table=5, .accent=.2f, .drive=.5f,.sub=.6f) },
{ "Escalera", 0, V(WAVE, 1,0,0,.01f,2,.4f,1,.45f,.4f, ER|A|S_, .table=6, .accent=0) },
{ "Armonicos", -1, V(WAVE, 1,.5f,0,.2f,3,1.5f,.2f,.5f,.7f, A|S_|LS, .table=6, .accent=.1f, .lfo_hz=.15f,.lfo_amount=1) },
{ "Didgeridoo", -2, V(WAVE, .9f,.2f,0,.05f,2,.4f,.2f,.15f,.5f, A|S_|LS|MONO, .table=6, .accent=.3f, .lfo_hz=1.4f,.lfo_amount=.35f,.drive=.5f,.sub=.3f) },
{ "Silbato", 1, V(WAVE, 1,.12f,0,.04f,1,.25f,.3f,.45f,.45f, A|S_|LP|MONO, .table=6, .accent=0, .glide=.05f,.lfo_hz=6,.lfo_amount=.12f,.noise=.05f) },
{ "Resonador", -1, V(WAVE, .95f,.9f,0,.001f,.4f,.2f,.9f,.6f,.35f, ER|A, .table=6, .accent=.4f, .arp=ARP_DOWN) },
{ "Rezo tibetano", -2, V(WAVE, .85f,.35f,.05f,1,4,3,.2f,.35f,1, A|S_|LS, .table=6, .accent=.6f, .lfo_hz=.07f,.lfo_amount=.5f,.chord=3) },
{ "Chatarra", -1, V(WAVE, .9f,.7f,.2f,.001f,.3f,.2f,.7f,.4f,.35f, ER|A, .table=7, .accent=.3f, .drive=.6f) },
{ "Turbina", -1, V(WAVE, .6f,.3f,.4f,1,3,1,.2f,.25f,.5f, A|S_|LS|LF, .table=7, .accent=.9f, .lfo_hz=.3f,.lfo_amount=.8f,.drive=.7f) },
{ "Gong digital", -2, V(WAVE, .95f,.6f,0,.005f,6,5,.6f,.4f,.95f, EI|ER|A, .table=7, .accent=.5f) },
{ "Cyborg", -1, V(WAVE, .7f,.5f,.35f,.003f,.8f,.15f,.3f,.3f,.2f, A|S_|LS|MONO, .table=7, .accent=.4f, .lfo_hz=5.75f,.lfo_amount=.9f,.drive=.8f,.glide=.1f) },
{ "Lamina", 1, V(WAVE, 1,.15f,0,.001f,1.2f,.9f,.6f,.6f,.65f, ER|A, .table=7, .accent=.2f) },
{ "Colmena", 0, V(WAVE, .75f,.35f,.2f,.4f,2,1.2f,.3f,.45f,.7f, A|S_|LS, .table=7, .accent=1, .lfo_hz=.5f,.lfo_amount=.6f) },
{ "Trance de ondas", 0, V(WAVE, .78f,.68f,.2f,.005f,1,.5f,.4f,.65f,.5f, EI|A|S_, .table=0, .accent=1, .pump=.9f,.drive=.3f,.sub=.4f) },
{ "Final epico", 0, V(WAVE, .88f,.45f,.1f,.05f,3,2,.3f,.65f,.95f, EI|A|S_|LS, .table=1, .accent=1, .chord=5,.lfo_hz=.2f,.lfo_amount=.5f,.pump=.7f,.drive=.3f,.sub=.4f) },
};
/* Slots 300 to 399, left dot: two engines at once. Main sound, then octave and balance of the second (0 main, .5 both, 1 second), then the second.
 * Arpeggio, chord, gate, pump, drive, delay, reverb and tempo come from the main sound. */
typedef struct { const char *name; int octave; Params p; int under; float mix; Params q; } Layered;
#define Q(e,c,sh,q,at,de,re,ea,fl,...) V(e,c,sh,q,at,de,re,ea,0,0,fl,__VA_ARGS__)
static const Layered layered[] = {
/* 00: trance anthems */
{ "Monstruo doble",   0, V(TRANCE,.74f,.62f,.20f,.003f,1.2f,.50f,.35f,.45f,.40f, EI|A|S_, .sub=.5f,.drive=.35f,.pump=.5f), -1,.60f, Q(FOLD,.66f,.60f,.30f,.004f,1.2f,.50f,.50f, EI|ER|A|S_|LS, .lfo_hz=.4f,.lfo_amount=.6f) },
{ "Coro supremo",     0, V(TRANCE,.76f,.70f,.10f,.030f,2,.90f,.25f,.45f,.80f, EI|A|S_, .sub=.4f,.pump=.6f), 0,.55f, Q(CHOIR,.82f,.05f,0,.120f,2,1.2f,.20f, A|S_|LP, .lfo_hz=4.8f,.lfo_amount=.05f) },
{ "Pared de sierras", 0, V(TRANCE,.86f,.90f,.05f,.004f,1.5f,.45f,.20f,.35f,.35f, EI|A|S_, .drive=.5f,.pump=.8f,.sub=.6f), -1,.50f, Q(HOOVER,.68f,.45f,.10f,.005f,1.5f,.45f,.25f, EI|A|S_, .saws=5) },
{ "Himno de cristal", 0, V(TRANCE,.78f,.55f,.15f,.004f,1,.50f,.30f,.65f,.55f, EI|A|S_, .pump=.4f), 1,.50f, Q(FM,0,0,0,.002f,1.8f,.8f,.90f, EI|A, .ratio=3.5f,.index=2.5f,.level=1) },
{ "Fiesta mayor",     0, V(TRANCE,.80f,.65f,.15f,.004f,1,.40f,.30f,.50f,.45f, EI|A|S_, .chord=2,.pump=.9f,.sub=.5f,.drive=.3f), 0,.45f, Q(ORGAN,.85f,.80f,0,.004f,1,.25f,.20f, A|S_) },
{ "Drama menor",      0, V(TRANCE,.70f,.75f,.20f,.010f,1.5f,.60f,.35f,.55f,.60f, EI|A|S_, .chord=1,.pump=.9f,.sub=.5f), 1,.60f, Q(GRAIN,.95f,.35f,.50f,.060f,3,1.5f,.20f, A|S_|LS, .table=0,.spray=.5f,.dens=.8f,.accent=.4f,.lfo_hz=.2f,.lfo_amount=.5f) },
{ "Compuerta triple", 0, V(TRANCE,.78f,.60f,.25f,.005f,2,.50f,.25f,.55f,.50f, EI|A|S_|LF, .gate=2,.lfo_hz=.15f,.lfo_amount=.4f,.drive=.3f), 0,.50f, Q(CHOIR,.90f,.80f,.10f,.005f,2,.50f,.20f, A|S_|LS, .lfo_hz=.4f,.lfo_amount=.6f) },
{ "Subidon",          0, V(TRANCE,.45f,.80f,.35f,4,3,.80f,.80f,.50f,.70f, EI|A|S_, .sub=.3f,.drive=.4f), 0,.45f, Q(NOISE,.30f,.10f,.45f,5,3,.80f,1, EI|A|S_, .penv=.3f) },
{ "Amanecer doble",   0, V(TRANCE,.50f,.75f,.10f,1.2f,4,2.5f,.35f,.45f,.95f, EI|A|S_|LF, .lfo_hz=.06f,.lfo_amount=.4f), 1,.45f, Q(GRAIN,.95f,.35f,.45f,1.5f,4,3,.20f, A|S_|LS, .table=0,.spray=.6f,.dens=.6f,.accent=.6f,.lfo_hz=.1f,.lfo_amount=.4f) },
{ "Estadio lleno",    0, V(TRANCE,.82f,.70f,.10f,.010f,2,.70f,.20f,.40f,.70f, EI|A|S_, .chord=3,.pump=1,.sub=.6f,.drive=.4f), 1,.50f, Q(TRANCE,.88f,.95f,0,.030f,2,.90f,.20f, A|S_, .saws=5) },
{ "Metales trance",   0, V(TRANCE,.62f,.50f,.15f,.020f,.5f,.30f,.70f,.45f,.45f, EI|A|S_, .drive=.5f,.pump=.5f,.sub=.3f), 0,.50f, Q(FM,0,0,.15f,.060f,.45f,.30f,.80f, EI|A|S_, .ratio=1,.index=4,.feedback=.15f) },
{ "Ibiza",            0, V(TRANCE,.66f,.45f,.20f,.002f,.35f,.25f,.65f,.65f,.45f, EI|A, .chord=6,.pump=.7f,.sub=.3f), 0,.55f, Q(FM,0,0,.05f,.002f,1.4f,.40f,.90f, EI|A, .ratio=1,.index=1.8f,.feedback=.05f) },
{ "Catedral de luz",  0, V(TRANCE,.72f,.85f,.05f,.200f,3,2,.20f,.50f,1, EI|A|S_, .pump=.4f), 0,.55f, Q(ORGAN,.90f,1,0,.080f,2,1.5f,.20f, A|S_, .saws=7) },
{ "Laser y sierra",   0, V(TRANCE,.80f,.60f,.15f,.004f,.8f,.35f,.30f,.60f,.35f, EI|A|S_, .drive=.4f,.pump=.6f,.sub=.4f), 0,.50f, Q(SYNC,.85f,.15f,.10f,.003f,.45f,.30f,1, ER|A|S_, .saws=7) },
{ "Goa",              0, V(TRANCE,.42f,.35f,.60f,.002f,.22f,.12f,.60f,.60f,.30f, EI|A|LF, .arp=ARP_WIDE,.lfo_hz=.08f,.lfo_amount=.5f,.bpm=145,.drive=.4f), 0,.50f, Q(ACID,.38f,.2f,.75f,.002f,.18f,.10f,.60f, EI|A, .accent=.5f) },
{ "Psicodelia",      -1, V(TRANCE,.38f,.30f,.65f,.002f,.14f,.08f,.70f,.45f,.20f, EI|A|LF, .arp=ARP_ROLL,.saws=3,.bpm=145,.sub=.5f,.lfo_hz=.12f,.lfo_amount=.6f,.drive=.5f), 1,.40f, Q(FOLD,.80f,.35f,.30f,.001f,.10f,.08f,.80f, ER|A, .accent=.5f) },
{ "Nebulosa",         0, V(TRANCE,.60f,.90f,.20f,.500f,3,2,.30f,.60f,.95f, EI|A|S_|LF, .gate=5,.lfo_hz=.1f,.lfo_amount=.6f), 0,.55f, Q(WAVE,.75f,.30f,.05f,.600f,4,2.5f,.20f, A|S_|LS, .table=4,.accent=.8f,.lfo_hz=.08f,.lfo_amount=.7f) },
{ "Puno al cielo",    0, V(TRANCE,.60f,.55f,.25f,.001f,.18f,.14f,.90f,.60f,.45f, EI|A, .chord=1,.drive=.5f,.pump=.5f,.sub=.4f), 0,.45f, Q(CHOIR,.90f,.70f,0,.002f,.20f,.18f,.50f, EI|A, .saws=5) },
{ "Tres mil watts",  -1, V(TRANCE,.84f,.80f,.20f,.003f,1.5f,.30f,.20f,.25f,.25f, EI|A|S_, .chord=5,.drive=.9f,.pump=1,.sub=.8f), 0,.50f, Q(REESE,.70f,.60f,.20f,.004f,1.5f,.30f,.20f, A|S_, .saws=3) },
{ "Ultimo tren",      0, V(TRANCE,.55f,.40f,.30f,.002f,.25f,.20f,.65f,.75f,.55f, EI|A, .arp=ARP_UPDOWN,.echo_sync=.75f), 0,.55f, Q(STRING,.92f,.70f,.05f,.001f,1.2f,.60f,.20f, A|S_, .saws=7) },
/* 20: acid with company */
{ "Acido y coro",    -1, V(ACID,.36f,0,.82f,.002f,.28f,.05f,.55f,.45f,.45f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=0,.drive=.5f,.accent=.7f), 1,.45f, Q(CHOIR,.85f,.10f,0,.010f,.6f,.25f,.30f, ER|A|S_|MONO, .saws=5) },
{ "Acido blindado",  -2, V(ACID,.32f,0,.85f,.002f,.30f,.05f,.55f,.25f,.10f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=1,.drive=.8f,.accent=.9f,.sub=.4f), 0,.50f, Q(REESE,.42f,.55f,.20f,.002f,.30f,.05f,.40f, EI|A|S_|MONO, .saws=3) },
{ "Acido espacial",  -1, V(ACID,.34f,.3f,.86f,.002f,.24f,.05f,.60f,.80f,.70f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=4,.drive=.3f,.accent=.6f), 1,.50f, Q(GRAIN,.95f,.30f,.35f,.002f,1.2f,.60f,.20f, A|S_|MONO, .table=2,.spray=.5f,.dens=.5f,.accent=.2f) },
{ "Acido martillo",  -2, V(ACID,.28f,1,.88f,.002f,.12f,.05f,.70f,.20f,.08f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=7,.drive=1,.accent=1,.sub=.6f), 1,.40f, Q(HOOVER,.55f,.60f,.30f,.002f,.12f,.05f,.60f, EI|A|S_|MONO, .penv=.6f,.saws=5) },
{ "Dos trescientos", -2, V(ACID,.30f,0,.90f,.002f,.35f,.05f,.50f,.35f,.15f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=2,.drive=.6f,.accent=.8f), 1,.50f, Q(ACID,.38f,1,.80f,.002f,.15f,.05f,.60f, EI|A|S_|MONO, .accent=.6f) },
{ "Acido de metal",  -2, V(ACID,.36f,.5f,.84f,.002f,.26f,.05f,.55f,.40f,.20f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=5,.drive=.7f,.accent=.8f), 0,.50f, Q(FM,0,0,.30f,.002f,.20f,.05f,1, EI|A|MONO, .ratio=1.41f,.index=5,.feedback=.3f) },
{ "Acido de cuerda", -1, V(ACID,.34f,0,.78f,.002f,.22f,.05f,.60f,.55f,.35f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=6,.drive=.3f,.accent=.6f), 0,.55f, Q(STRING,.90f,.80f,.10f,.001f,.8f,.20f,.20f, A|S_|MONO, .saws=7) },
{ "Acido hablador",  -2, V(ACID,.33f,0,.80f,.002f,.40f,.05f,.50f,.35f,.15f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=3,.drive=.6f,.accent=.7f,.sub=.4f), 0,.60f, Q(WAVE,.80f,.40f,.15f,.002f,.30f,.05f,.70f, ER|A|S_|MONO|LS, .table=2,.accent=.4f,.lfo_hz=1.7f,.lfo_amount=.6f) },
{ "Acido supersaw",  -1, V(ACID,.36f,0,.84f,.002f,.25f,.05f,.55f,.60f,.40f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=4,.drive=.4f,.accent=.7f,.pump=.6f), 1,.50f, Q(TRANCE,.50f,.60f,.30f,.003f,.30f,.15f,.60f, EI|A|S_|MONO, .saws=7) },
{ "Acido pantano",   -2, V(ACID,.24f,1,.92f,.002f,.80f,.05f,.45f,.65f,.40f, EI|A|S_|MONO|LF, .arp=ARP_ACID,.pattern=0,.bpm=110,.drive=.5f,.accent=.9f,.glide=.14f,.lfo_hz=.07f,.lfo_amount=.5f,.sub=.5f), 0,.45f, Q(GRAIN,.70f,.60f,.80f,.010f,2,.40f,.20f, A|S_|MONO, .table=5,.spray=.6f,.dens=.6f,.accent=0) },
{ "Acido a mano",     0, V(ACID,.36f,0,.88f,.002f,.60f,.12f,.55f,.60f,.35f, EI|A|S_|MONO, .glide=.08f,.drive=.7f), -1,.50f, Q(SYNC,.65f,.35f,.20f,.003f,.60f,.12f,.60f, EI|ER|A|S_|MONO, .glide=.08f) },
{ "Acido en quintas",-1, V(ACID,.40f,.3f,.70f,.002f,.20f,.05f,.55f,.50f,.40f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=6,.chord=3,.accent=.6f,.pump=.8f,.drive=.3f), 0,.50f, Q(ORGAN,.75f,.60f,.10f,.002f,.18f,.06f,.50f, EI|A|S_|MONO, .saws=7) },
{ "Acido azaroso",   -2, V(ACID,.32f,.4f,.90f,.002f,.24f,.05f,.60f,.50f,.25f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=8,.seed=23,.drive=.6f,.accent=.9f), 1,.45f, Q(WAVE,.70f,.30f,.30f,.002f,.15f,.08f,.80f, EI|ER|A|S_|MONO, .table=5,.accent=.2f) },
{ "Acido plegado",   -2, V(ACID,.34f,0,.86f,.002f,.30f,.05f,.55f,.30f,.15f, EI|A|S_|MONO|LS, .arp=ARP_ACID,.pattern=8,.seed=61,.steps=12,.drive=.8f,.accent=.8f,.lfo_hz=.3f,.lfo_amount=.6f), 0,.50f, Q(FOLD,.60f,.50f,.30f,.002f,.30f,.05f,.70f, ER|A|S_|MONO, .saws=7) },
{ "Acido fantasma",  -1, V(ACID,.30f,0,.94f,.002f,.35f,.05f,.50f,.75f,.90f, EI|A|S_|MONO, .arp=ARP_ACID,.pattern=2,.accent=.7f,.drive=.2f), 1,.55f, Q(NOISE,.45f,.15f,.92f,.004f,.50f,.30f,.40f, EI|A|S_|MONO, .saws=7) },
/* 35: leads */
{ "Solista supremo",  0, V(TRANCE,.86f,.50f,.10f,.005f,1,.35f,.25f,.70f,.50f, EI|A|S_|MONO|LP, .glide=.07f,.lfo_hz=5.4f,.lfo_amount=.10f,.drive=.5f), 1,.45f, Q(SYNC,.85f,.35f,.10f,.005f,1,.35f,.30f, ER|A|S_|MONO|LP, .glide=.07f,.lfo_hz=5.4f,.lfo_amount=.10f) },
{ "Sirena de rave",   0, V(HOOVER,.80f,.60f,.15f,.010f,1,.35f,.20f,.55f,.45f, EI|A|S_|MONO, .glide=.14f,.penv=.8f,.drive=.5f,.sub=.4f), 1,.45f, Q(TRANCE,.85f,.75f,0,.010f,1,.35f,.20f, A|S_|MONO, .glide=.10f,.penv=.4f) },
{ "Voz de acero",     0, V(SYNC,.80f,.30f,.15f,.010f,1,.35f,.40f,.65f,.50f, ER|A|S_|MONO|LP, .glide=.10f,.lfo_hz=5.6f,.lfo_amount=.12f,.drive=.4f), 0,.60f, Q(CHOIR,.90f,.35f,0,.040f,1,.40f,.40f, ER|A|S_|MONO|LP, .glide=.10f,.lfo_hz=5.6f,.lfo_amount=.12f) },
{ "Flauta y sierra",  1, V(TRANCE,.70f,.20f,.10f,.020f,.8f,.30f,.20f,.65f,.60f, EI|A|S_|MONO|LP, .saws=3,.glide=.06f,.lfo_hz=5.2f,.lfo_amount=.10f), 0,.60f, Q(GRAIN,.90f,.60f,.55f,.030f,1,.30f,.20f, A|S_|MONO|LP, .table=4,.spray=.15f,.dens=.8f,.accent=0,.glide=.06f,.lfo_hz=5.2f,.lfo_amount=.10f) },
{ "Navaja",           0, V(SYNC,.92f,.55f,.25f,.002f,.50f,.20f,.80f,.55f,.25f, EI|ER|A|S_|MONO, .glide=.04f,.drive=.8f), 0,.50f, Q(FOLD,.90f,.60f,.20f,.002f,.50f,.20f,.70f, ER|A|S_|MONO, .glide=.04f) },
{ "Trompetas",        0, V(TRANCE,.60f,.35f,.15f,.040f,.6f,.25f,.60f,.45f,.45f, EI|A|S_|MONO, .glide=.05f,.drive=.4f,.saws=5), 0,.60f, Q(FM,0,0,.25f,.050f,.60f,.25f,.70f, EI|A|S_|MONO|LP, .glide=.05f,.ratio=1,.index=5,.feedback=.25f,.lfo_hz=5.4f,.lfo_amount=.05f) },
{ "Teremin",          1, V(WAVE,.70f,.05f,0,.080f,1,.40f,.20f,.55f,.70f, A|S_|MONO|LP, .table=0,.accent=0,.glide=.25f,.lfo_hz=6,.lfo_amount=.22f), 0,.50f, Q(CHOIR,.80f,.98f,0,.120f,1,.50f,.20f, A|S_|MONO|LP, .glide=.25f,.lfo_hz=6,.lfo_amount=.22f) },
{ "Ocho bits gordo",  0, V(WAVE,.90f,.95f,0,.001f,.40f,.08f,.20f,.45f,.15f, A|S_|MONO, .table=0,.accent=.1f,.glide=.03f,.drive=.3f), -1,.50f, Q(ACID,.55f,1,.30f,.001f,.40f,.08f,.40f, EI|A|S_|MONO, .glide=.03f) },
{ "Guitarra laser",   0, V(STRING,.95f,.95f,.20f,.001f,3,.40f,.30f,.55f,.40f, A|S_|MONO|LP, .drive=1,.glide=.06f,.lfo_hz=5.5f,.lfo_amount=.08f), 0,.40f, Q(SYNC,.75f,.20f,.15f,.004f,1.2f,.30f,.50f, ER|A|S_|MONO|LP, .glide=.06f,.lfo_hz=5.5f,.lfo_amount=.08f) },
{ "Grito",            1, V(FOLD,.85f,.55f,.35f,.010f,1,.30f,.40f,.60f,.45f, ER|A|S_|MONO|LP, .glide=.12f,.drive=.9f,.lfo_hz=6.2f,.lfo_amount=.15f), -1,.45f, Q(ACID,.50f,0,.92f,.010f,.60f,.30f,.50f, EI|A|S_|MONO|LP, .glide=.12f,.lfo_hz=6.2f,.lfo_amount=.15f) },
{ "Duo",              0, V(TRANCE,.82f,.40f,.10f,.006f,1,.35f,.20f,.65f,.50f, EI|A|S_|LP, .chord=3,.lfo_hz=5.3f,.lfo_amount=.07f,.saws=5), 0,.50f, Q(WAVE,.90f,.60f,.10f,.006f,1,.35f,.30f, A|S_|LP, .table=1,.accent=.5f,.lfo_hz=5.3f,.lfo_amount=.07f) },
{ "Electro violin",   0, V(WAVE,.78f,.35f,.10f,.080f,1.5f,.35f,.20f,.45f,.65f, A|S_|MONO|LP|LS, .table=1,.accent=.4f,.glide=.07f,.lfo_hz=5.7f,.lfo_amount=.12f), 0,.50f, Q(GRAIN,.88f,.55f,.60f,.060f,1.5f,.40f,.20f, A|S_|MONO|LP, .table=1,.spray=.1f,.dens=.9f,.accent=0,.glide=.07f,.lfo_hz=5.7f,.lfo_amount=.12f) },
{ "Turbo hoover",    -1, V(HOOVER,.85f,.80f,.30f,.004f,1,.25f,.20f,.40f,.35f, EI|A|S_|MONO|LF, .glide=.10f,.penv=1,.drive=1,.sub=.8f,.lfo_hz=7,.lfo_amount=.3f), 0,.50f, Q(REESE,.80f,.90f,.10f,.004f,1,.25f,.20f, A|S_|MONO, .glide=.10f,.penv=.7f) },
{ "Pajaro robot",     1, V(FM,0,0,.10f,.002f,.35f,.20f,.80f,.70f,.45f, EI|ER|A|S_|MONO, .ratio=2,.index=3,.feedback=.1f,.glide=.10f), 0,.50f, Q(WAVE,.95f,.30f,.10f,.002f,.35f,.20f,.80f, ER|A|S_|MONO|LS, .table=2,.accent=.1f,.glide=.10f,.lfo_hz=9,.lfo_amount=.5f) },
{ "Himno final",      0, V(TRANCE,.84f,.60f,.10f,.006f,1.2f,.50f,.25f,.75f,.65f, EI|A|S_|LP, .chord=4,.lfo_hz=5.2f,.lfo_amount=.05f,.pump=.5f,.drive=.4f), 0,.50f, Q(HOOVER,.72f,.35f,.10f,.010f,1.2f,.50f,.20f, EI|A|S_, .saws=5) },
/* 50: basses */
{ "Bajo monstruo",   -2, V(REESE,.48f,.50f,.25f,.003f,.60f,.12f,.50f,.05f,.05f, EI|A|S_|MONO, .sub=.9f,.drive=.7f,.glide=.05f), 0,.50f, Q(TRANCE,.45f,.30f,.20f,.003f,.40f,.12f,.60f, EI|A|S_|MONO, .glide=.05f,.saws=5) },
{ "Bajo de goma y sub",-2,V(ACID,.28f,1,.55f,.002f,.16f,.06f,.65f,.15f,.05f, EI|A, .arp=ARP_ROLL,.sub=.8f,.drive=.4f), 0,.45f, Q(FM,0,0,.10f,.002f,.18f,.06f,1, EI|A, .ratio=1,.index=2.5f,.feedback=.1f) },
{ "Bajo de piedra",  -2, V(WAVE,.45f,.30f,.35f,.002f,.28f,.10f,.70f,.05f,.05f, EI|ER|A|S_|MONO, .table=3,.accent=.4f,.drive=.8f,.sub=.8f,.glide=.03f), 0,.50f, Q(FOLD,.50f,.55f,.20f,.002f,.35f,.10f,.60f, EI|ER|A|S_|MONO, .glide=.03f) },
{ "Bajo galope",     -2, V(TRANCE,.38f,.20f,.25f,.002f,.16f,.05f,.60f,.05f,0, EI|A, .arp=ARP_ROLL,.saws=3,.sub=.9f,.drive=.5f,.bpm=140), 1,.40f, Q(STRING,.80f,.50f,.10f,.001f,.30f,.05f,.40f, EI|A, .saws=7) },
{ "Bajo abismal",    -2, V(REESE,.36f,.80f,.45f,.010f,2,.30f,.20f,.15f,.30f, A|S_|MONO|LF, .sub=1,.drive=.6f,.glide=.10f,.lfo_hz=.2f,.lfo_amount=.6f), 0,.45f, Q(CHOIR,.55f,.80f,.10f,.030f,2,.35f,.20f, A|S_|MONO|LS, .glide=.10f,.lfo_hz=.13f,.lfo_amount=.6f) },
{ "Bajo neuronal",   -2, V(WAVE,.65f,.45f,.45f,.003f,1,.10f,.20f,.05f,.05f, A|S_|MONO|LS|LF, .table=7,.accent=.6f,.lfo_hz=6.9f,.lfo_amount=.8f,.drive=1,.sub=.6f), 1,.55f, Q(FOLD,.75f,.60f,.40f,.003f,1,.10f,.20f, A|S_|MONO|LS|LF, .lfo_hz=1.73f,.lfo_amount=.9f) },
{ "Bajo de club",    -2, V(ORGAN,.50f,.10f,.10f,.002f,.25f,.08f,.60f,.10f,.05f, EI|A|S_|MONO, .sub=.7f,.drive=.4f), 0,.50f, Q(FM,0,0,.05f,.002f,.22f,.08f,.90f, EI|A|S_|MONO, .ratio=2,.index=2,.feedback=.05f) },
{ "Bajo slap",       -1, V(STRING,.85f,.65f,.15f,.001f,.80f,.15f,.60f,.05f,.08f, EI|A|S_, .sub=.6f,.drive=.5f), 0,.45f, Q(ACID,.35f,.6f,.50f,.001f,.14f,.10f,.80f, EI|A|S_, .accent=.6f) },
{ "Bajo gabber",     -2, V(HOOVER,.60f,.80f,.35f,.002f,.25f,.10f,.60f,.10f,.10f, EI|A|S_, .penv=1,.drive=1,.sub=1), 0,.45f, Q(NOISE,.55f,.60f,.30f,.001f,.18f,.10f,.70f, EI|A, .penv=.8f) },
{ "Bajo hipnotico",  -2, V(WAVE,.42f,.25f,.35f,.002f,.20f,.08f,.65f,.30f,.15f, EI|A|LS, .arp=ARP_ROLL,.table=5,.accent=.2f,.sub=.7f,.lfo_hz=.12f,.lfo_amount=.8f,.drive=.4f), 1,.40f, Q(GRAIN,.80f,.30f,.15f,.002f,.12f,.08f,.60f, EI|A, .table=6,.spray=.2f,.dens=.3f,.accent=0) },
{ "Bajo catedral",   -2, V(ORGAN,.70f,.90f,.10f,.010f,2,.40f,.20f,.20f,.85f, A|S_, .chord=7,.sub=.6f,.drive=.5f), 0,.50f, Q(REESE,.50f,.40f,.10f,.010f,2,.40f,.20f, A|S_, .saws=3) },
{ "Bajo mordida",    -2, V(SYNC,.60f,.25f,.35f,.002f,.25f,.08f,.80f,.10f,.05f, EI|ER|A|S_|MONO, .glide=.03f,.sub=.8f,.drive=.8f), 0,.50f, Q(ACID,.38f,0,.85f,.002f,.22f,.08f,.60f, EI|A|S_|MONO, .glide=.03f) },
{ "Bajo submarino",  -2, V(FM,0,0,.20f,.010f,.80f,.25f,.60f,.25f,.40f, EI|A|S_|MONO, .ratio=.5f,.index=2.5f,.feedback=.2f,.sub=.9f,.glide=.08f), 1,.45f, Q(GRAIN,.60f,.40f,.70f,.040f,2,.40f,.20f, A|S_|MONO, .table=5,.spray=.4f,.dens=.7f,.accent=0) },
{ "Bajo fanfarria",  -1, V(TRANCE,.50f,.35f,.20f,.010f,.40f,.12f,.70f,.20f,.20f, EI|A|S_|MONO, .sub=.8f,.drive=.7f,.saws=5), -1,.50f, Q(HOOVER,.45f,.40f,.20f,.010f,.40f,.12f,.60f, EI|A|S_|MONO, .penv=.2f,.saws=5) },
{ "Bajo electrico",  -2, V(STRING,.70f,.40f,.05f,.001f,1.6f,.12f,.20f,0,.08f, A|S_, .sub=.5f,.drive=.3f), 0,.35f, Q(FM,0,0,0,.002f,.60f,.12f,.90f, EI|A, .ratio=1,.index=1.2f) },
/* 65: pads and atmospheres */
{ "Oceano",           0, V(NOISE,.45f,.10f,.10f,1.5f,4,3,.20f,.40f,.95f, A|S_|LF, .lfo_hz=.09f,.lfo_amount=.8f), 0,.75f, Q(WAVE,.60f,.30f,.05f,1.2f,4,3,.20f, A|S_|LS, .table=0,.accent=.8f,.lfo_hz=.07f,.lfo_amount=.6f) },
{ "Santuario",        0, V(CHOIR,.80f,.10f,0,.500f,3,2,.20f,.40f,1, A|S_|LS, .lfo_hz=.08f,.lfo_amount=.3f), -1,.50f, Q(ORGAN,.60f,.25f,0,.300f,3,2,.20f, A|S_, .saws=7) },
{ "Aurora doble",     0, V(WAVE,.72f,.30f,.05f,1.2f,4,3,.20f,.60f,1, A|S_|LS, .table=4,.accent=.8f,.lfo_hz=.06f,.lfo_amount=.7f), 1,.50f, Q(GRAIN,1,.50f,.30f,1.5f,4,3,.20f, A|S_, .table=2,.spray=1,.dens=.6f,.accent=.7f) },
{ "Seda negra",      -1, V(REESE,.45f,.35f,.10f,.800f,3,2,.20f,.45f,.85f, A|S_|LF, .lfo_hz=.11f,.lfo_amount=.5f,.sub=.3f), 1,.55f, Q(CHOIR,.70f,.75f,0,1,3,2.2f,.20f, A|S_|LS, .lfo_hz=.07f,.lfo_amount=.4f) },
{ "Bosque electrico", 0, V(GRAIN,.80f,.35f,.60f,.800f,4,3,.20f,.60f,.95f, A|S_|LS, .table=4,.spray=.7f,.dens=.7f,.accent=.4f,.lfo_hz=.09f,.lfo_amount=.7f), 0,.50f, Q(WAVE,.55f,.40f,.20f,1,4,3,.20f, A|S_|LS|LF, .table=1,.accent=.6f,.lfo_hz=.13f,.lfo_amount=.6f) },
{ "Hielo y fuego",    0, V(FM,0,0,0,.300f,3,2,.60f,.55f,.90f, EI|A|S_, .ratio=5.02f,.index=1.2f), -1,.55f, Q(TRANCE,.42f,.70f,.25f,.600f,3,2,.40f, EI|A|S_, .saws=7) },
{ "Orquesta gigante", 0, V(GRAIN,.85f,.45f,.75f,.250f,3,1.2f,.20f,.30f,.85f, A|S_, .table=1,.spray=.4f,.dens=.9f,.accent=.1f,.sub=.4f), 0,.50f, Q(TRANCE,.55f,.60f,.05f,.200f,3,1.2f,.30f, EI|A|S_, .saws=7) },
{ "Marea coral",      0, V(CHOIR,.75f,.90f,0,.400f,3,2,.20f,.50f,.95f, A|S_|LS|LF, .lfo_hz=.14f,.lfo_amount=.6f), 0,.50f, Q(GRAIN,.80f,.20f,.80f,.600f,3,2.5f,.20f, A|S_|LS, .table=0,.spray=.4f,.dens=.8f,.accent=.2f,.lfo_hz=.06f,.lfo_amount=.7f) },
{ "Via lactea",       1, V(GRAIN,.95f,.50f,.40f,1,5,4,.20f,.75f,1, A|S_, .table=2,.spray=.9f,.dens=.7f,.accent=.5f), -2,.60f, Q(REESE,.40f,.25f,.05f,1.5f,5,3.5f,.20f, A|S_|LF, .lfo_hz=.05f,.lfo_amount=.5f) },
{ "Tormenta solar",  -1, V(FOLD,.60f,.45f,.40f,1.5f,4,3,.20f,.60f,.95f, A|S_|LS|LF, .lfo_hz=.12f,.lfo_amount=.8f,.drive=.6f), 0,.45f, Q(NOISE,.55f,0,.60f,2,4,3,.20f, A|S_|LF, .lfo_hz=.21f,.lfo_amount=.9f) },
{ "Himalaya",        -1, V(WAVE,.85f,.35f,.05f,.800f,4,3,.20f,.40f,1, A|S_|LS, .table=6,.accent=.5f,.lfo_hz=.07f,.lfo_amount=.6f,.chord=3), 0,.55f, Q(CHOIR,.65f,.80f,0,.700f,4,3,.20f, A|S_, .saws=5) },
{ "Suspenso",         0, V(STRING,.60f,.60f,.10f,.300f,6,3,.20f,.70f,.95f, A|S_|LF, .lfo_hz=.3f,.lfo_amount=.5f), 0,.65f, Q(GRAIN,.60f,.70f,.90f,1.2f,4,3,.20f, A|S_|LS, .table=1,.spray=.8f,.dens=.9f,.accent=0,.lfo_hz=.05f,.lfo_amount=.9f) },
{ "Nave nodriza",    -2, V(TRANCE,.42f,1,.35f,2,5,4,.30f,.45f,.95f, EI|A|S_|LF, .lfo_hz=.05f,.lfo_amount=.7f,.sub=.7f,.drive=.5f), 1,.50f, Q(WAVE,.60f,.60f,.35f,2.5f,5,4,.20f, A|S_|LS|LF, .table=7,.accent=1,.lfo_hz=.08f,.lfo_amount=.9f) },
{ "Bombeo celestial", 0, V(CHOIR,.88f,.30f,0,.050f,2,1,.20f,.45f,.80f, A|S_, .chord=6,.pump=1,.sub=.4f), 0,.50f, Q(TRANCE,.68f,.65f,.10f,.050f,2,1,.20f, A|S_, .saws=5) },
{ "Memoria",          0, V(FM,0,0,.05f,.002f,2.5f,1,.90f,.50f,.80f, EI|A, .ratio=1,.index=1.5f,.feedback=.05f), 0,.55f, Q(GRAIN,.85f,.50f,.80f,.300f,4,3,.20f, A|S_, .table=8,.spray=.4f,.dens=.9f,.accent=.2f) },
/* 80: plucks and arpeggios */
{ "Pluck trance",     0, V(TRANCE,.42f,.45f,.25f,.001f,.22f,.18f,.80f,.70f,.45f, EI|A, .pump=.3f), 0,.50f, Q(STRING,.90f,.75f,.05f,.001f,1,.40f,.20f, A|S_, .saws=7) },
{ "Lluvia de arpas",  0, V(STRING,.92f,.80f,0,.001f,2,1.2f,.20f,.70f,.70f, A|S_, .arp=ARP_WIDE), 1,.45f, Q(FM,0,0,0,.001f,.70f,.60f,.90f, EI|A, .ratio=4,.index=1.5f) },
{ "Reloj de cristal", 1, V(FM,0,0,0,.001f,.25f,.20f,.80f,.65f,.40f, EI|A, .ratio=7,.index=1.4f,.arp=ARP_UP,.echo_sync=.5f), -1,.50f, Q(WAVE,.60f,.10f,.10f,.001f,.18f,.15f,.80f, EI|A, .table=0,.accent=.2f) },
{ "Marimba y sierra", 0, V(FM,0,0,0,.001f,.30f,.25f,1,.60f,.45f, EI|A, .ratio=4,.index=1.6f,.arp=ARP_RANDOM), 0,.50f, Q(TRANCE,.38f,.40f,.20f,.001f,.18f,.15f,.70f, EI|A, .saws=5) },
{ "Secuencia berlin",-1, V(ACID,.38f,0,.60f,.002f,.16f,.08f,.65f,.65f,.40f, EI|A|LF, .arp=ARP_UPDOWN,.lfo_hz=.07f,.lfo_amount=.6f,.bpm=122,.echo_sync=.75f), 1,.45f, Q(WAVE,.50f,.55f,.35f,.001f,.14f,.10f,.70f, EI|A|LS, .table=1,.accent=.3f,.lfo_hz=.11f,.lfo_amount=.8f) },
{ "Coro picado doble",0, V(CHOIR,.92f,.10f,0,.002f,.16f,.14f,.60f,.70f,.55f, ER|A, .arp=ARP_UPDOWN,.pump=.4f), 0,.50f, Q(TRANCE,.50f,.50f,.20f,.001f,.18f,.15f,.70f, EI|A, .saws=5) },
{ "Organo saltarin",  0, V(ORGAN,.65f,.50f,.10f,.001f,.14f,.08f,.60f,.40f,.20f, EI|A, .chord=6,.drive=.4f,.echo_sync=.75f,.pump=.5f), 0,.45f, Q(FM,0,0,.05f,.001f,.18f,.10f,.90f, EI|A, .ratio=2,.index=2,.feedback=.05f) },
{ "Koto de neon",     0, V(GRAIN,.92f,.40f,.35f,.001f,1.5f,.60f,.20f,.60f,.45f, A|S_, .table=3,.spray=.2f,.dens=.5f,.accent=0,.arp=ARP_DOWN), 0,.45f, Q(SYNC,.55f,.25f,.25f,.001f,.14f,.12f,.90f, EI|ER|A, .saws=7) },
{ "Campanas de rave", 0, V(HOOVER,.55f,.60f,.25f,.001f,.20f,.15f,.80f,.60f,.45f, EI|A, .chord=1,.drive=.5f,.pump=.5f), 1,.55f, Q(WAVE,.95f,.40f,0,.001f,1.5f,1,.80f, ER|A, .table=4,.accent=.1f) },
{ "Ultima estrella",  1, V(WAVE,.90f,.15f,0,.001f,.60f,.80f,.80f,.80f,.85f, ER|A, .table=4,.accent=.2f,.arp=ARP_RANDOM,.bpm=126), -1,.50f, Q(STRING,.80f,.55f,0,.001f,2,1,.20f, A|S_, .saws=7) },
/* 90: wild */
{ "Fin del mundo",   -2, V(TRANCE,.60f,1,.60f,.005f,3,1,.40f,.50f,.70f, EI|A|S_|LF, .drive=1,.sub=1,.lfo_hz=.4f,.lfo_amount=1,.gate=6), 0,.50f, Q(FOLD,.70f,.80f,.40f,.005f,3,1,.30f, A|S_|LS, .lfo_hz=.33f,.lfo_amount=1) },
{ "Fabrica",         -1, V(GRAIN,.85f,.10f,.20f,.001f,1,.20f,.20f,.35f,.35f, A|S_|LS, .table=6,.spray=.3f,.dens=.4f,.accent=0,.drive=.9f,.gate=7,.lfo_hz=.5f,.lfo_amount=.8f), -1,.50f, Q(WAVE,.60f,.70f,.40f,.002f,1,.20f,.30f, A|S_|LS, .table=7,.accent=.8f,.lfo_hz=2.3f,.lfo_amount=.8f) },
{ "Abduccion",        0, V(FM,0,0,.10f,.300f,2,1.5f,.30f,.65f,.80f, A|S_|LFO_RATIO|LP, .ratio=1.5f,.index=4,.lfo_hz=.4f,.lfo_amount=1), 0,.50f, Q(SYNC,.70f,.50f,.40f,.400f,2,1.5f,.20f, A|S_|LS|LP, .lfo_hz=.37f,.lfo_amount=1) },
{ "Insectos",         1, V(GRAIN,.95f,.20f,.02f,.050f,2,.80f,.20f,.50f,.60f, A|S_|LB, .table=6,.spray=1,.dens=.9f,.accent=.4f,.lfo_hz=.6f,.lfo_amount=.7f), 0,.45f, Q(FM,0,0,.80f,.050f,2,.80f,.20f, A|S_|LFO_INDEX|LFO_FEEDBACK, .ratio=4.03f,.index=5,.feedback=.8f,.lfo_hz=11,.lfo_amount=.9f) },
{ "Agujero acido",   -2, V(ACID,.30f,0,.97f,.002f,.60f,.20f,.50f,.85f,.85f, EI|A|S_|LF, .drive=.9f,.accent=1,.lfo_hz=.15f,.lfo_amount=.9f,.gate=4,.echo_sync=1.5f), 2,.45f, Q(NOISE,.40f,.30f,.97f,.010f,.80f,.40f,.30f, EI|A|S_|LF, .lfo_hz=.7f,.lfo_amount=.9f) },
{ "Radio marciana",   0, V(WAVE,.90f,.50f,.10f,.010f,1,.40f,.20f,.55f,.50f, A|S_|LS|LP, .table=2,.accent=.2f,.lfo_hz=3.1f,.lfo_amount=.5f), 0,.55f, Q(GRAIN,.80f,.30f,.50f,.010f,2,.40f,.20f, A|S_|LS, .table=7,.spray=.4f,.dens=.4f,.accent=0,.lfo_hz=.3f,.lfo_amount=1) },
{ "Motor de curvatura",-2,V(HOOVER,.40f,.90f,.60f,3,3,1.5f,.80f,.45f,.70f, EI|A|S_|LF, .drive=.8f,.sub=.8f,.penv=.5f,.lfo_hz=9,.lfo_amount=.3f), 1,.45f, Q(SYNC,.50f,.10f,.40f,4,3,1.5f,1, EI|ER|A|S_, .penv=.5f) },
{ "Explosion",       -1, V(NOISE,.45f,.25f,.35f,.001f,2.5f,2.5f,.80f,.55f,1, EI|A, .penv=-1,.sub=1,.drive=.9f), -1,.45f, Q(FM,0,0,.90f,.001f,2,2,1, EI|EF|A, .ratio=.71f,.index=9,.feedback=.9f) },
{ "Caja de fantasmas",1, V(FM,0,0,0,.001f,1.2f,1,.90f,.75f,.95f, EI|A|LFO_PITCH, .ratio=7,.index=1,.lfo_hz=4,.lfo_amount=.12f), -1,.55f, Q(CHOIR,.60f,.95f,.10f,.500f,3,2.5f,.20f, A|S_|LP|LS, .lfo_hz=3.6f,.lfo_amount=.12f) },
{ "El monstruo despierta",-2,V(TRANCE,.30f,.90f,.55f,5,4,2,1,.50f,.80f, EI|A|S_|LF, .drive=.9f,.sub=1,.lfo_hz=.3f,.lfo_amount=.4f,.chord=5), 0,.50f, Q(CHOIR,.45f,.60f,.20f,5,4,2,.80f, EI|ER|A|S_|LS, .lfo_hz=.25f,.lfo_amount=.7f) },
};
#define LAYERED ((int)(sizeof layered / sizeof layered[0]))
#pragma GCC diagnostic pop
#undef Q
#undef V
#undef LF
#undef LS
#undef LP
#undef LB
#undef P
#undef EI
#undef ER
#undef EF
#undef A
#undef S_
#define FACTORY ((int)(sizeof factory / sizeof factory[0]))
/* First preset of each engine, in the order of the Params engine numbers (FM is last on the keyboard). */
static const unsigned char first_slot[ENGINES] = { 74, 0, 12, 24, 30, 36, 42, 47, 52, 58, 63, 68, 100, 150 };
/* Written by tools/check_presets.py so presets have similar loudness. */
static const float factory_level[] = { 0.92f,0.76f,0.77f,2.09f,2.28f,3.48f,1.10f,1.08f,0.64f,1.23f,1.71f,0.59f,0.91f,0.77f,0.81f,1.65f,1.13f,0.60f,0.67f,0.78f,1.88f,3.09f,0.70f,0.87f,0.55f,0.77f,0.74f,1.14f,1.66f,1.03f,0.66f,0.85f,1.26f,1.45f,1.08f,0.77f,1.05f,1.99f,2.37f,3.07f,3.14f,0.78f,14.50f,4.71f,0.71f,20.85f,1.51f,0.78f,3.46f,0.87f,3.45f,0.54f,0.93f,0.75f,1.16f,0.83f,0.84f,2.24f,2.09f,0.82f,3.40f,1.46f,2.00f,3.97f,7.83f,3.95f,0.55f,1.81f,1.50f,1.00f,1.30f,3.62f,1.72f,1.65f,1.14f,2.78f,2.39f,0.93f,1.86f,1.20f,3.39f,1.38f,1.29f,1.92f,0.77f,1.49f,0.37f,1.18f,1.80f,0.76f,2.82f,0.88f,1.19f,1.31f,4.36f,0.45f,1.30f,2.03f,1.30f,2.84f,1.28f,2.78f,2.32f,1.52f,7.00f,2.14f,1.40f,2.85f,2.30f,7.45f,2.67f,1.29f,4.30f,2.21f,5.86f,2.60f,1.33f,2.82f,2.11f,2.73f,2.60f,2.62f,1.75f,2.51f,1.59f,2.16f,1.91f,2.75f,1.28f,1.47f,1.52f,1.40f,1.01f,4.10f,0.99f,2.06f,3.57f,1.51f,3.43f,1.43f,6.05f,2.15f,1.06f,1.01f,1.36f,0.70f,3.36f,1.03f,3.12f,0.44f,1.53f,1.22f,2.02f,0.70f,2.65f,2.29f,1.81f,2.21f,0.99f,0.72f,4.19f,2.95f,1.64f,2.13f,0.78f,0.78f,0.81f,0.90f,0.67f,1.16f,0.90f,1.50f,2.72f,1.19f,1.31f,2.28f,1.01f,0.89f,0.86f,3.25f,1.13f,3.23f,0.74f,1.62f,4.32f,0.93f,1.49f,0.84f,0.52f,1.38f,1.57f,0.43f,1.33f,0.70f,0.94f,0.91f,1.28f,1.34f,0.78f,0.33f };
static const float layered_level[] = { 0.68f,0.70f,0.54f,1.30f,0.40f,0.66f,0.80f,0.66f,0.74f,0.38f,0.73f,2.03f,0.64f,0.67f,0.82f,1.23f,1.02f,1.35f,0.77f,1.93f,0.59f,0.78f,0.48f,0.92f,0.64f,0.70f,0.85f,0.79f,0.61f,0.55f,0.63f,1.00f,0.67f,0.93f,0.42f,0.55f,0.51f,0.59f,1.15f,0.67f,0.85f,1.24f,0.79f,0.91f,0.78f,0.66f,0.92f,0.81f,0.46f,0.41f,0.63f,0.86f,0.79f,0.95f,0.68f,1.07f,0.53f,0.74f,0.81f,1.38f,0.28f,0.74f,1.74f,0.66f,1.23f,8.21f,0.40f,0.58f,0.38f,1.23f,0.53f,1.26f,0.25f,0.98f,0.45f,0.40f,5.94f,0.45f,0.29f,1.07f,2.80f,2.86f,0.89f,1.22f,3.75f,1.15f,1.88f,1.60f,1.00f,0.55f,0.85f,1.01f,0.46f,1.90f,0.66f,1.02f,0.59f,0.42f,0.79f,0.50f };
/* Brings the second engine to the loudness of the main one before the balance. */
static const float layer_trim[] = { 1.30f,1.11f,0.97f,0.91f,0.85f,2.26f,0.88f,1.55f,1.99f,0.84f,0.58f,0.47f,0.75f,1.25f,1.07f,1.71f,0.89f,0.83f,0.95f,2.07f,0.70f,1.08f,1.48f,0.94f,0.86f,1.07f,1.74f,1.00f,1.13f,1.96f,1.71f,0.77f,1.11f,1.03f,2.68f,0.86f,1.04f,0.76f,1.65f,1.36f,0.54f,1.31f,0.70f,0.71f,0.87f,0.71f,1.91f,0.92f,1.62f,0.83f,0.96f,1.39f,1.00f,1.89f,1.89f,1.09f,0.92f,0.60f,2.06f,3.26f,0.86f,1.07f,1.55f,0.90f,0.97f,0.10f,2.38f,2.30f,1.23f,0.45f,1.51f,0.59f,3.79f,1.18f,3.51f,0.84f,0.26f,0.42f,1.77f,9.00f,2.61f,0.19f,3.42f,1.66f,0.91f,2.05f,0.55f,1.98f,0.24f,5.29f,1.22f,0.99f,2.51f,0.15f,1.55f,1.79f,0.90f,0.45f,0.55f,1.25f };
#endif
