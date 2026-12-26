/* The few ALSA calls used here. The board has libasound but not its headers. */
#ifndef AUDIO_H
#define AUDIO_H
typedef struct snd_pcm snd_pcm_t; typedef struct snd_mixer snd_mixer_t; typedef struct snd_mixer_elem snd_mixer_elem_t;
enum { PCM_PLAYBACK = 0, PCM_CAPTURE = 1, PCM_NONBLOCK = 1, PCM_S16_LE = 2, PCM_RW_INTERLEAVED = 3 };
int snd_pcm_open(snd_pcm_t **, const char *, int stream, int mode);
int snd_pcm_set_params(snd_pcm_t *, int format, int access, unsigned channels, unsigned rate, int resample, unsigned latency_us);
int snd_pcm_get_params(snd_pcm_t *, unsigned long *buffer, unsigned long *period);
long snd_pcm_writei(snd_pcm_t *, const void *, unsigned long);
long snd_pcm_readi(snd_pcm_t *, void *, unsigned long); int snd_pcm_start(snd_pcm_t *);
int snd_pcm_recover(snd_pcm_t *, int err, int silent);
int snd_pcm_drain(snd_pcm_t *); int snd_pcm_close(snd_pcm_t *);
const char *snd_strerror(int);
int snd_mixer_open(snd_mixer_t **, int); int snd_mixer_attach(snd_mixer_t *, const char *);
int snd_mixer_selem_register(snd_mixer_t *, void *, void *); int snd_mixer_load(snd_mixer_t *);
snd_mixer_elem_t *snd_mixer_first_elem(snd_mixer_t *); snd_mixer_elem_t *snd_mixer_elem_next(snd_mixer_elem_t *);
const char *snd_mixer_selem_get_name(snd_mixer_elem_t *);
int snd_mixer_selem_set_playback_volume_all(snd_mixer_elem_t *, long); int snd_mixer_selem_set_capture_volume_all(snd_mixer_elem_t *, long); int snd_mixer_close(snd_mixer_t *);
#endif
