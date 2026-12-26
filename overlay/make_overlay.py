"""Print-and-cut MOSTRO overlays. Needs reportlab and the DejaVu Sans Condensed fonts.
python3 make_overlay.py [--width MM] [--height MM]
Width: full yellow panel, left to right. Height: top edge of the panel to its bottom edge.
Positions come from a flattened photo at a nominal 235 x 122 mm. Measure yours and pass the real size."""
import argparse
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen import canvas
ap = argparse.ArgumentParser(); ap.add_argument("--width", type=float, default=235); ap.add_argument("--height", type=float, default=122)
a = ap.parse_args(); SX, SY = a.width / 235, a.height / 122
for n, f in (("R", "DejaVuSansCondensed"), ("B", "DejaVuSansCondensed-Bold")): pdfmetrics.registerFont(TTFont(n, f"/usr/share/fonts/TTF/{f}.ttf"))
PW, PH = 279.4, 215.9                           # US Letter landscape, also prints on A4
OX, OY = (PW - a.width) / 2, 13                 # where the panel's top left corner lands on the page
KNOB = dict(vol=(31.6,16.3), idx=(30.4,42), rel=(56.8,42.2), fb=(84,42), lam=(55.9,74), lfr=(83,74.3), eam=(145.2,42.4),
            att=(173.8,42.4), dec=(201.8,42.4), eco=(145.4,74.4), gli=(173.6,74.4))
BTN = dict(sub=(98,54.1), rec=(29.2,77.1), lru=(96.7,86.2), eru=(131.7,54.2), amp=(159.7,54.2), sus=(188.1,54.3), plus=(184.6,12), minus=(184.5,22.5),
           tap=(159.4,86.1), esc=(192,71.9), ton=(205.3,72), om=(192,83.3), op=(205.2,83.3))
LED = dict(sub=(98.1,46.1), rec=(29.4,69.3), amp=(159.8,46.3), sus=(188.2,46.3)); ELED = (132, (37.7, 42, 46.3)); LLED = (97.6, (65, 69.3, 73.6, 77.9))
KR, BR, LR = 8.2, 4.9, 1.8                      # hole radii
TOP_H, S0, S1 = 92.6, 113.6, 121.6              # top piece height, lower strip limits
KEY0, KEYP = 11.9, 18.68
MADE = "Hecho en Colombia por Outer Space Sounds"   # top left on every sheet, in both languages
INK, HOT, SOFT = (.1, .1, .12), (.85, .1, .35), (.42, .42, .46)

class Sheet:
    def __init__(s, c): s.c = c
    def xy(s, x, y): return (OX + x * SX) * mm, (PH - OY - y * SY) * mm
    def text(s, x, y, t, size=2.6, font="B", col=INK, w=None, al="c"):
        pt = size * mm
        if w: pt = min(pt, pt * w * SX * mm / max(1, pdfmetrics.stringWidth(t, font, pt)))
        s.c.setFont(font, pt); s.c.setFillColorRGB(*col); X, Y = s.xy(x, y)
        {"c": s.c.drawCentredString, "l": s.c.drawString, "r": s.c.drawRightString}[al](X, Y, t)
        return pt / mm
    def hole(s, x, y, r, test):
        X, Y = s.xy(x, y); s.c.setLineWidth(.5); s.c.setStrokeColorRGB(0, 0, 0)
        s.c.setFillColorRGB(*((1, 1, 1) if test else (.9, .9, .9))); s.c.circle(X, Y, r * mm, fill=1)
        if test: s.c.line(X - 1.2*mm, Y, X + 1.2*mm, Y); s.c.line(X, Y - 1.2*mm, X, Y + 1.2*mm)
    def box(s, x0, y0, x1, y1, fill=None, r=0):
        X, Y = s.xy(x0, y1); X2, Y2 = s.xy(x1, y0); s.c.setLineWidth(.5); s.c.setStrokeColorRGB(0, 0, 0)
        if fill: s.c.setFillColorRGB(*fill)
        s.c.roundRect(X, Y, X2 - X, Y2 - Y, r * mm, fill=1 if fill else 0)

# Each engine: title, subtitle, oscillator heading, shape knob (name, hint), short name for the route lights.
L = dict(
 es=dict(k=dict(vol=("volumen",""), idx=("FILTRO","brillo"), fb=("RESONANCIA",""), lam=("cantidad","izq: nota · der: libre"), lfr=("velocidad",""),
   eam=("cantidad","abre el filtro"), att=("ataque",""), dec=("caída","y relajación"), eco=("DELAY","+ TEMPO: repetir"), gli=("gliss","")), polo="poli",
  acidk=dict(fb=("RESONANCIA","chillido"), eam=("ENV MOD","golpe del filtro"), att=("ACENTO","fuerza"), dec=("CAÍDA","del filtro"), gli=("SLIDE","tiempo")),
  eng=(("TRANCE","supersaw · 7 sierras · estéreo","SUPERSAW",("GROSOR","desafinación"),"grosor"), ("ÁCIDO","bajo 303 · 16 pasos · acento y slide","OSCILADOR",("ONDA","sierra a cuadrada"),"onda"),
   ("HOOVER","rave · pulsos que se mueven","PULSOS",("MOVIMIENTO","ancho de pulso"),"mov."), ("REESE","bajo oscuro · 3 sierras","SIERRAS",("BATIDO","desafinación"),"batido"),
   ("SYNC","solista agresivo · hard sync","SYNC",("SYNC","armónicos"),"sync"), ("CUERDAS","cuerda pulsada · modelo físico","CUERDA",("MATERIAL","nylon a metal"),"material"),
   ("ÓRGANO","8 tubos · altavoz giratorio","TUBOS",("REGISTROS","suave a lleno"),"registros"), ("CORO","voces · formantes","VOZ",("VOCAL","a · e · i · o · u"),"vocal"),
   ("PLIEGUE","onda plegada · metálico","PLIEGUE",("PLIEGUES","dulce a salvaje"),"pliegues"), ("RUIDO","subidas · viento · impactos","RUIDO",("TONO","ruido a sierras"),"tono"),
   ("BATERÍA","12 sonidos · uno por tecla","BATERÍA",("AFINACIÓN","grave a agudo"),"afinac."),
   ("GRANULAR","nubes de granos · 9 sonidos","GRANOS",("POSICIÓN","lugar del sonido"),"posición"), ("ONDAS","wavetable · 8 tablas · 4 lectores","TABLA",("ONDA","recorre la tabla"),"onda"), ("DOBLE","dos motores a la vez · 100 sonidos","DOS MOTORES",("CARÁCTER","de los dos motores"),"carácter")), fm="FM",
  graink=dict(fb=("TAMAÑO","del grano")), size="tamaño", fn7={11:"SONIDO",12:"TABLA",13:"BALANCE"}, spray="DISPERSIÓN",
  fn=("ACORDE","ARPEGIO","ENGANCHE","GATE","PUMP","REVERB","RITMO DELAY","SIERRAS","DISTORSIÓN","RUIDO","BPM −","BPM +"), acidfn={1:"PATRÓN",7:"AL AZAR",9:"LARGO"},
  drums=("bombo","aro","caja","palmas","caja 2","tom grave","hi-hat","tom medio","hi-hat pie","tom agudo","hi-hat ab.","platillo"), drumdec=("LARGO","de los golpes"),
  common=dict(env="ENVOLVENTE", lfo="LFO", fx="EFECTOS", loop="LOOPER", keys="TECLADO", amp="amp", sus="sost.", flt="filtro", pitch="tono", route="ruta", save="preset", hold="+ y −: guardar", tap="TEMPO", tap2="mantener + tecla", scale="escala", root="tónica", oct="− octava +", plus="+ tecla",
   banks="+ / −: preset.   TEMPO y + / −: de 10 en 10.   Escala y tónica y + / −: banco (sin puntos; derecho; los dos = tuyos; izquierdo = DOBLE).   Escala y tónica y octava − / +: GRANULAR / ONDAS.",
   strip="Rojo: mantener TEMPO + tecla.   Negro: mantener escala y tónica a la vez + tecla = motor.   Gris: mantener escala + tecla.   Solo tónica + tecla = nota base.",
   drumstrip="Rojo: mantener TEMPO + tecla.   Negro: mantener escala y tónica a la vez + tecla = motor.   Gris: el sonido de cada tecla.",
   scales=("cromática","mayor","menor","dórica","frigia","lidia","mixolidia","locria","menor arm.","penta. may.","penta. men.","blues"),
   test="PRUEBA DE TAMAÑO: recorta esta hoja primero", how=("1. Imprime al 100 % (tamaño real), sin ajustar a la página. La regla debe medir 100 mm exactos.",
    "2. Mide tu panel amarillo. Este dibujo usa {w:g} mm de ancho y {h:g} mm de alto.", "3. Prueba los agujeros con los botones y perillas antes de cortar la hoja buena."),
   cut="Recorta el contorno y las zonas grises. La tira va debajo de las teclas.")),
 en=dict(k=dict(vol=("volume",""), idx=("FILTER","brightness"), fb=("RESONANCE",""), lam=("amount","left: note · right: free"), lfr=("speed",""),
   eam=("amount","opens the filter"), att=("attack",""), dec=("decay","and release"), eco=("DELAY","+ TEMPO: repeats"), gli=("glide","")), polo="poly",
  acidk=dict(fb=("RESONANCE","squelch"), eam=("ENV MOD","filter punch"), att=("ACCENT","strength"), dec=("DECAY","of the filter"), gli=("SLIDE","time")),
  eng=(("TRANCE","supersaw · 7 saws · stereo","SUPERSAW",("FATNESS","detune"),"fatness"), ("ACID","303 bass · 16 steps · accent and slide","OSCILLATOR",("WAVE","saw to square"),"wave"),
   ("HOOVER","rave · moving pulses","PULSES",("MOTION","pulse width"),"motion"), ("REESE","dark bass · 3 saws","SAWS",("BEATING","detune"),"beating"),
   ("SYNC","aggressive lead · hard sync","SYNC",("SYNC","harmonics"),"sync"), ("STRINGS","plucked string · physical model","STRING",("MATERIAL","nylon to metal"),"material"),
   ("ORGAN","8 pipes · rotating speaker","PIPES",("DRAWBARS","soft to full"),"drawbars"), ("CHOIR","voices · formants","VOICE",("VOWEL","a · e · i · o · u"),"vowel"),
   ("FOLD","folded wave · metallic","FOLDER",("FOLDS","sweet to wild"),"folds"), ("NOISE","risers · wind · impacts","NOISE",("TONE","noise to saws"),"tone"),
   ("DRUMS","12 sounds · one per key","DRUMS",("TUNING","low to high"),"tuning"),
   ("GRANULAR","grain clouds · 9 sounds","GRAINS",("POSITION","place in the sound"),"position"), ("WAVES","wavetable · 8 tables · 4 readers","TABLE",("WAVE","moves through the table"),"wave"), ("DOUBLE","two engines at once · 100 sounds","TWO ENGINES",("CHARACTER","of both engines"),"character")), fm="FM",
  graink=dict(fb=("SIZE","of the grain")), size="size", fn7={11:"SOUND",12:"TABLE",13:"BALANCE"}, spray="SPRAY",
  fn=("CHORD","ARP","LATCH","GATE","PUMP","REVERB","DELAY RHYTHM","SAWS","DRIVE","NOISE","BPM −","BPM +"), acidfn={1:"PATTERN",7:"RANDOM",9:"LENGTH"},
  drums=("kick","rim","snare","clap","snare 2","low tom","hi-hat","mid tom","pedal hat","high tom","open hat","crash"), drumdec=("LENGTH","of the hits"),
  common=dict(env="ENVELOPE", lfo="LFO", fx="EFFECTS", loop="LOOPER", keys="KEYBOARD", amp="amp", sus="sustain", flt="filter", pitch="pitch", route="route", save="preset", hold="+ and −: save", tap="TEMPO", tap2="hold + key", scale="scale", root="root", oct="− octave +", plus="+ key",
   banks="+ / −: preset.   TEMPO and + / −: by 10.   Scale and root and + / −: bank (no dots; right; both = yours; left = DOUBLE).   Scale and root and octave − / +: GRANULAR / WAVES.",
   strip="Red: hold TEMPO + key.   Black: hold scale and root together + key = engine.   Grey: hold scale + key.   Root alone + key = root note.",
   drumstrip="Red: hold TEMPO + key.   Black: hold scale and root together + key = engine.   Grey: the sound on each key.",
   scales=("chromatic","major","minor","dorian","phrygian","lydian","mixolydian","locrian","harm. minor","major penta","minor penta","blues"),
   test="SIZE TEST: cut this sheet first", how=("1. Print at 100% (actual size), not fit to page. The ruler must measure exactly 100 mm.",
    "2. Measure your yellow panel. This drawing uses {w:g} mm wide and {h:g} mm high.", "3. Try the holes over the knobs and buttons before cutting the good sheet."),
   cut="Cut the outline and the grey areas. The strip goes below the keys.")))

def engine(t, n):                               # everything printed for engine n
    title, sub, osc, rel, short = t["eng"][n]; m = t["common"]; k = dict(t["k"], rel=rel); fn = list(t["fn"]); acid, drum = n == 1, n == 10
    if acid: k.update(t["acidk"]); [fn.__setitem__(i, v) for i, v in t["acidfn"].items()]
    elif n in t["fn7"]: fn[7] = t["fn7"][n]
    elif n not in (0, 2): fn[7] = ""
    grain = n == 11
    if grain: k.update(t["graink"]); fn[9] = t["spray"]
    if drum: k["dec"] = t["drumdec"]; k["att"] = k["gli"] = ("", ""); fn[0] = fn[1] = fn[2] = ""
    return dict(title=title, sub=sub, osc=osc, k=k, fn=fn, keys=m["keys"], rec=("rec/play",), amp="" if drum else m["amp"], sus="" if drum else m["sus"], subl="" if drum else "SUB", polo="" if acid or drum else t["polo"],
        env=(m["flt"], short, t["size"] if grain else "reso"), lfo=(m["flt"], short, t["size"] if grain else "reso", m["pitch"]), low=t["drums"] if drum else m["scales"], strip=m["drumstrip" if drum else "strip"])

def holes(s, test):
    for p in KNOB.values(): s.hole(*p, KR, test)
    for p in BTN.values(): s.hole(*p, BR, test)
    for p in LED.values(): s.hole(*p, LR, test)
    f = (1, 1, 1) if test else (.9, .9, .9)
    for x, ys in (ELED, LLED): s.box(x - LR, ys[0] - LR - .2, x + LR, ys[-1] + LR + .2, f, 1.5)
    s.box(189.9, 10.4, 210.5, 24.2, f, .6)

def page(c, lang, kind):
    s = Sheet(c); t = L[lang]; m = t["common"]; test = kind == "test"; e = None if test else engine(t, kind)
    s.box(0, 0, 235, TOP_H); s.box(0, S0, 235, S1); holes(s, test)
    for x in (.6, 230): s.hole(x, 117.4, 2.6, test)
    if test:
        s.text(108, 14, m["test"], 4.2, col=HOT)
        for k, p in list(KNOB.items()): s.text(p[0], p[1] + 12, engine(t, 0)["k"][k][0], 2, "R", SOFT, 17)
    else:
        s.text(112, 15.5, e["title"], 11, col=HOT); s.text(112, 21, e["sub"], 2.7, "R", SOFT)
        for k, (x, y) in KNOB.items():
            n, d = e["k"][k]; hot = n.isupper(); w = 17 if k in ("fb","eam","att") else 23
            if k == "vol": s.text(x, y + 11.4, n, 2.7); s.text(3, 4.4, MADE, 2.5, al="l"); continue
            if k == "gli" and e["polo"]: x += 2.6
            s.text(x, y + 11.6, n, 2.9 if hot else 2.7, col=HOT if hot else INK, w=w)
            if d: s.text(x, y + 14.3, d, 1.95, "R", SOFT, w)
        for x, y, n in ((56.8,31.5,e["osc"]),(173.8,31.5,m["env"]),(69.5,63.2,m["lfo"]),(159.5,63.2,m["fx"]),(198.6,63.2,e["keys"]),(29.3,64.3,m["loop"])): s.text(x, y, n, 3.1)
        s.text(98, 43.3, e["subl"], 2.5, col=HOT)
        s.text(159.8, 43.5, e["amp"], 2.4); s.text(188.2, 43.5, e["sus"], 2.4, w=14)
        s.text(29.2, 85.2, e["rec"][0], 2.5)
        for n, y in zip(e["env"], ELED[1]): s.text(129.4, y + .8, n, 2.2, "R", al="r")
        for n, y in zip(e["lfo"], LLED[1]): s.text(100.2, y + .8, n, 2.2, "R", al="l")
        s.text(126, 55, m["route"], 2.5, al="r"); s.text(102.4, 87, m["route"], 2.5, al="l")
        s.text(178.6, 13, "+", 3.4, al="r"); s.text(178.6, 23.4, "−", 3.4, al="r"); s.text(178.4, 17.4, m["save"], 2.5, al="r"); s.text(178.4, 20, m["hold"], 1.9, "R", SOFT, al="r")
        s.text(159.4, 77.4, m["tap"], 2.6, col=HOT); s.text(159.4, 79.8, m["tap2"], 1.75, "R", HOT, 11.5)
        s.text(192, 66.2 + .1, m["scale"], 2.2, w=12); s.text(205.3, 66.3, m["root"], 2.2, w=12); s.text(212, 72.8, m["plus"], 2, "R", SOFT, al="l")
        s.text(198.6, 90.9, m["oct"], 2.3)
        if e["polo"]: s.text(168, 86, e["polo"], 2.2, "R", al="c")
        for i in range(12):
            x = KEY0 + KEYP * i; s.text(x, 116.0, e["fn"][i], 2.2, col=HOT, w=17); s.text(x, 118.5, (t["eng"][:11] + ((t["fm"],),))[i][0], 2.0, "B", w=16); s.text(x, 120.9, e["low"][i], 1.95, "R", SOFT, w=16)
    c.setFillColorRGB(*INK); y = PH - OY - S1 * SY - 9
    lines = [h.format(w=a.width, h=a.height) for h in m["how"]] if test else [m["cut"], e["strip"], m["banks"]]
    for i, h in enumerate(lines):
        c.setFont("R", min(9, 9 * (PW - 2 * OX) * mm / pdfmetrics.stringWidth(h, "R", 9))); c.setFillColorRGB(*(INK if test or i == 0 else SOFT)); c.drawString(OX * mm, (y - 5.5 * i) * mm, h)
    ry = y - 5.5 * len(lines) - 5; c.setStrokeColorRGB(0, 0, 0); c.setLineWidth(.6); c.line(OX*mm, ry*mm, (OX+100)*mm, ry*mm)
    for i in range(11): c.line((OX+10*i)*mm, ry*mm, (OX+10*i)*mm, (ry + (3 if i % 5 == 0 else 1.8))*mm)
    c.setFillColorRGB(*INK); c.setFont("R", 8); c.drawString((OX + 102) * mm, ry * mm, "100 mm"); c.showPage()

for lang, name in (("es", "MOSTRO-overlay-es.pdf"), ("en", "MOSTRO-overlay-en.pdf")):
    c = canvas.Canvas(name, pagesize=(PW * mm, PH * mm)); c.setTitle("MOSTRO overlay")
    for k in ("test", *range(14)): page(c, lang, k)
    c.save()
