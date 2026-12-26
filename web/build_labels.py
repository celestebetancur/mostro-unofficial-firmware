"""Write labels.json from the printed overlay's own text and positions, so screen and paper always agree."""
import json, os, sys
here = os.path.dirname(os.path.abspath(__file__)); src = open(f"{here}/../overlay/make_overlay.py").read()
sys.argv = ["make_overlay.py"]; g = {}; exec(src[: src.index("\nfor lang, name in ((")], g)
FM = dict(es=dict(osc="OSCILADOR", idx="índice", rel="relación", fb="feedback", lfr="frecuencia", dec="relajación", eco="eco", sub="síntesis FM · 16 voces", route=("índice", "relación", "feedback", "afinación")),
          en=dict(osc="OSCILLATOR", idx="index", rel="ratio", fb="feedback", lfr="frequency", dec="release", eco="echo", sub="FM synthesis · 16 voices", route=("index", "ratio", "feedback", "pitch")))
out = dict(pos=dict(knob=g["KNOB"], btn=g["BTN"], led=g["LED"], env=g["ELED"], lfo=g["LLED"], key0=g["KEY0"], keyp=g["KEYP"]))
for lang in ("es", "en"):
    t = g["L"][lang]; e = [g["engine"](t, n) for n in range(14)]; more = e[11:]; e = e[:11]; f = FM[lang]; fm = g["engine"](t, 0)      # keyboard order, FM last
    k = dict(fm["k"]); k.update({n: (f[n], "") for n in ("idx", "rel", "fb", "lfr", "dec", "eco")}); k["eco"] = (f["eco"], fm["k"]["eco"][1]); k["eam"] = (k["eam"][0], "")
    fn = list(fm["fn"]); fn[7] = ""
    fm.update(title="FM", sub=f["sub"], osc=f["osc"], k=k, fn=fn, env=f["route"][:3], lfo=f["route"]); e.append(fm); e += more
    c = t["common"]; out[lang] = dict(engines=e, names=[x[0] for x in t["eng"][:11]] + ["FM"], extra=[x[0] for x in t["eng"][11:13]], common={n: c[n] for n in ("env", "lfo", "fx", "loop", "keys", "route", "save", "hold", "scale", "root", "oct", "tap", "scales")})
json.dump(out, open(f"{here}/labels.json", "w"), ensure_ascii=False, separators=(",", ":"))
