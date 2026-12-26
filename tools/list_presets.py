"""Write web/presets.json: engine, second engine and name of every built-in sound, and where the server finds them in saved files."""
import json, os, re, subprocess, tempfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); t = open(R + "/src/mostro.c").read()
preset = re.search(r"typedef struct \{ unsigned char magic.*?\} Preset;", t).group(0)
src = '#include "synth.h"\n#include "presets.h"\n#include <stddef.h>\n#include <stdio.h>\n' + preset + """
int main(void) { printf("{\\"at\\":{\\"engine\\":%zu,\\"name\\":%zu,\\"layer\\":%zu,\\"under\\":%zu},\\"sounds\\":[", offsetof(Preset, p.engine), offsetof(Preset, name), offsetof(Preset, layer.on), offsetof(Preset, layer.p.engine));
for (int i = 0; i < FACTORY; i++) printf("%s[%d,%d,-1,\\"%s\\"]", i ? "," : "", i, factory[i].p.engine, factory[i].name);
for (int i = 0; i < LAYERED; i++) printf(",[%d,%d,%d,\\"%s\\"]", 300 + i, layered[i].p.engine, layered[i].q.engine, layered[i].name); puts("]}"); }"""
with tempfile.TemporaryDirectory() as d:
    subprocess.run(["gcc", "-w", "-std=gnu11", "-I", R + "/src", "-x", "c", "-", "-o", d + "/l"], input=src.encode(), check=True); out = subprocess.check_output([d + "/l"])
j = json.loads(out); assert len(j["sounds"]) == 300; json.dump(j, open(R + "/web/presets.json", "w"), separators=(",", ":")); print("web/presets.json:", len(j["sounds"]), "sounds", j["at"])
