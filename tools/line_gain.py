"""Set the audio chip's input gain: python3 line_gain.py 0..119 (half dB steps). The start-up value is 32, 16 dB."""
import ctypes as C, sys
a = C.CDLL("libasound.so.2"); P = C.c_void_p
for f in ("snd_mixer_first_elem", "snd_mixer_elem_next"): getattr(a, f).restype = P
a.snd_mixer_selem_get_name.restype = C.c_char_p; m = P(); a.snd_mixer_open(C.byref(m), 0); a.snd_mixer_attach(m, b"hw:0"); a.snd_mixer_selem_register(m, None, None); a.snd_mixer_load(m); e = a.snd_mixer_first_elem(m)
while e:
    e = P(e)
    if a.snd_mixer_selem_get_name(e) == b"PGA":
        if len(sys.argv) > 1: a.snd_mixer_selem_set_capture_volume_all(e, C.c_long(int(sys.argv[1])))
        v = C.c_long(); w = C.c_long(); a.snd_mixer_selem_get_capture_volume(e, 0, C.byref(v)); a.snd_mixer_selem_get_capture_volume(e, 1, C.byref(w)); print("input gain", v.value, w.value)
    e = a.snd_mixer_elem_next(e)
