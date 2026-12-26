/* Quiet first-sound test on the MOSTRO codec: ./play_test [seconds]
 * DAC volume starts at -23.5 dB and rises to 0 dB over about 25 s. The output
 * stage stays at its -23.5 dB default, so the loudest path gain is -23.5 dB. */
#include "synth.h"
#include "audio.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static volatile sig_atomic_t stop; static void on_stop(int s) { (void)s; stop = 1; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static int die(const char *what, int e) { fprintf(stderr, "%s: %s\n", what, snd_strerror(e)); return 1; }
int main(int argc, char **argv) {
    const double secs = argc > 1 ? atof(argv[1]) : 20; int e;
    snd_mixer_t *m; snd_mixer_elem_t *vol = NULL;
    if ((e = snd_mixer_open(&m, 0)) < 0 || (e = snd_mixer_attach(m, "hw:0")) < 0 ||
        (e = snd_mixer_selem_register(m, NULL, NULL)) < 0 || (e = snd_mixer_load(m)) < 0) return die("mixer", e);
    for (snd_mixer_elem_t *x = snd_mixer_first_elem(m); x; x = snd_mixer_elem_next(x))
        if (!strcmp(snd_mixer_selem_get_name(x), "PCM")) vol = x;
    if (!vol) { fprintf(stderr, "PCM volume not found\n"); return 1; }
    snd_mixer_selem_set_playback_volume_all(vol, 80);
    snd_pcm_t *pcm; unsigned long buffer, period;
    if ((e = snd_pcm_open(&pcm, "hw:0", PCM_PLAYBACK, 0)) < 0) return die("open", e);
    if ((e = snd_pcm_set_params(pcm, PCM_S16_LE, PCM_RW_INTERLEAVED, 2, SR, 0, 40000)) < 0) return die("format", e);
    snd_pcm_get_params(pcm, &buffer, &period);
    printf("48 kHz stereo, buffer %lu, period %lu frames\n", buffer, period); fflush(stdout);
    signal(SIGINT, on_stop); signal(SIGTERM, on_stop);
    static Synth s; synth_init(&s, 4); s.p.volume = 0.8f;
    const int notes[8] = { 45, 57, 60, 64, 67, 64, 60, 57 }, blocks_per_note = SR / BLOCK / 3;
    long frames = 0, base = 0, t = 0; int dropouts = 0, level = 80; double t0 = 0;
    while (!stop && (double)frames / SR < secs) {
        int16_t out[256 * 2];
        for (int i = 0; i < 256; i += BLOCK, t++) {
            if (t % blocks_per_note == 0) {
                long k = t / blocks_per_note;
                synth_note_off(&s, notes[(k + 7) % 8]); synth_note_on(&s, notes[k % 8], 100);
                s.p.index = 1 + (k / 8 % 4); s.p.ratio = k / 32 % 2 ? 3.5f : 2;
                if (level < 127 && k) { level += 1; snd_mixer_selem_set_playback_volume_all(vol, level); }
            }
            float b[BLOCK], r[BLOCK]; synth_render(&s, b, r);
            for (int n = 0; n < BLOCK; n++) out[2 * (i + n)] = (int16_t)(b[n] * 32000), out[2 * (i + n) + 1] = (int16_t)(r[n] * 32000);
        }
        for (long done = 0; done < 256;) {
            long w = snd_pcm_writei(pcm, out + 2 * done, 256 - done);
            if (w < 0) { dropouts++; if ((e = snd_pcm_recover(pcm, (int)w, 1)) < 0) return die("write", e); if (dropouts > 200) return die("too many errors", (int)w); }
            else done += w;
        }
        long before = frames; frames += 256;
        if (!t0 && frames > SR) { t0 = now(); base = frames; }
        else if (t0 && before / (5 * SR) != frames / (5 * SR)) {
            printf("%4lds rate %.1f Hz, dropouts %d, DAC %.1f dB\n", frames / SR, (frames - base) / (now() - t0), dropouts, (level - 127) * 0.5); fflush(stdout);
        }
    }
    if (!stop) snd_pcm_drain(pcm);
    snd_pcm_close(pcm); snd_mixer_selem_set_playback_volume_all(vol, 80); snd_mixer_close(m); return 0;
}
