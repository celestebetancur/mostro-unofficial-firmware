# MOSTRO firmware

**Español** · [English below](#english)

Nuevo firmware NO-OFICIAL pero monstruoso para el sintetizador **MOSTRO** de Outer Space Sounds, hecho en Colombia. Convierte el sinte FM original en una monstruosidad pero conserva el FM como uno de sus motores.

![Plantilla para imprimir](docs/overlay-es.png)

## Qué hace
- **14 motores:** trance, acid, hoover, reese, sync, cuerdas, órgano, coro, fold, ruido, batería, FM, granular y wavetable
- **300 sonidos incluidos,** 100 de ellos con dos motores a la vez, y 100 espacios para los tuyos
- **Para tocar:** arpegios, patrones de acid, gate, pump, acordes que siguen la escala, looper, delay y reverb
- **Cinco entradas CV:** gate, pitch (1 V por octava), índice, relación y feedback
- **MIDI** por USB, y por el puerto serial.
- **Página web en vivo** que muestra el panel del motor activo y permite elegir sonidos
- **Plantillas para imprimir** y poner sobre el panel, en español e inglés: [`overlay/`](overlay)
- **Se puede desconectar sin apagar:** el sistema es de solo lectura y solo se escriben tus sonidos. No lo desconectes mientras guardas un sonido

## Instalación
Necesitas una microSD **de repuesto** de 2 GB o más. Se borra todo lo que tenga. El almacenamiento interno del MOSTRO no se toca (No puedo garantizar esto o la integridad del firmware original).

1. Descarga la imagen (`.img.xz`) desde la página de Releases.
2. Grábala en la microSD con [balenaEtcher](https://etcher.balena.io). No hace falta descomprimirla.
3. Apaga el MOSTRO y desconecta su fuente y el USB.
4. Pon la tarjeta en la BeagleBone, conecta la fuente propia del MOSTRO y enciéndelo. (Si no bootea en nuevo firmware, desconectalo, y enciendolo precionando el botoncito al lado del puerdo usb)
5. Suena después de medio minuto, más o menos. El MIDI por USB aparece al minuto y medio.
6. Con el cable USB conectado al computador, abre http://192.168.7.2:8080 para ver el panel en vivo.

Más detalles, en inglés: [INSTALL.md](INSTALL.md).

## Entradas CV: qué voltaje esperan
Todas trabajan de **0 a 5 V** y necesitan la fuente propia del MOSTRO: solo con USB no funcionan.

| Entrada | Qué hace | Rango |
|---|---|---|
| **gate** | Toca una nota mientras está alto | Se activa por encima de unos 2,9 V. Lo mejor es 0 V apagado y 5 V encendido |
| **pitch** | Elige la nota, 1 V por octava, ajustada al semitono | 0 V = C1, 1 V = C2 ... 5 V = C6 |
| **índice, relación, feedback** | Mueven el control alrededor de su perilla | 2,5 V = donde está la perilla, 5 V = máximo, 0 V = un cuarto de la perilla |

- Muchos módulos envían más: gates de 8 o 10 V, o LFO de −5 a +5 V. Usa un atenuador, y un offset si la señal baja de 0 V.
- Una entrada sin cable no cambia nada. Un voltaje fijo cercano a 1,1 V en índice, relación o feedback se lee como si no hubiera cable.

## Página web en vivo
1. Conecta el MOSTRO a un computador con el cable **USB** y espera unos dos minutos después de encenderlo.
2. Abre **http://192.168.7.2:8080** en el navegador. Escribe `http`, no `https`. No necesita internet ni contraseña.
3. Verás el panel del motor activo, las perillas moviéndose y el voltaje de cada entrada CV.
4. El botón **Presets** abre la lista de sonidos. Las flechas ← y → pasan de uno a otro.

Si no abre, revisa que el cable USB sea de datos y no solo de carga. Se ha probado desde Linux; en Windows y macOS aún no.
Si tu computador pierde internet al conectar el MOSTRO, dale prioridad a tu Wi-Fi: el MOSTRO no da internet.


## Antes de usarlo
- Se ha probado en **un solo** MOSTRO. La afinación del CV se midió en esa unidad.
- Mantén las entradas CV entre **0 y 5 V**, con la fuente propia del MOSTRO conectada. No se conoce el límite real.
- No tiene garantía (En serio no tiene... pero vale la pena de veritas de veritas). 

## Compilar y probar
En la placa, o en un computador con Linux solo para las pruebas (necesita gcc, make y python3 con numpy):

    make test && ./test check
    python3 tools/make_tables.py
    cd tools && python3 check_controls.py && python3 check_cv.py

`make mostro` compila el sinte en la placa. Cómo funciona todo, pin por pin (en inglés): [docs/TECHNICAL.md](docs/TECHNICAL.md).

## Créditos y licencia
Este firmware es software libre bajo la **Licencia Pública General de GNU (GPL), versión 3**: ver [LICENSE](LICENSE). Si compartes una versión modificada, comparte también su código.

Es un programa nuevo. No contiene código del [firmware original](https://gitlab.com/vega.rafael/mostro/mostro-c) de Rafael Vega y Jaime Aranguren, que solo se usó para confirmar las conexiones.

---

<a id="english"></a>

# English

New firmware for the **MOSTRO** synth by Outer Space Sounds, made in Colombia. It turns the original FM synth into a trance and acid machine and keeps FM as one of its engines.

![Printable overlay](docs/overlay.png)

## What it does
- **14 engines:** trance supersaw, acid, hoover, reese, sync, strings, organ, choir, fold, noise, drums, FM, granular and wavetable
- **300 built-in sounds,** 100 of them playing two engines at once, plus 100 places for your own
- **Performance:** arpeggios, acid patterns, gate, pump, chords that follow the scale, looper, delay and reverb
- **Five CV inputs:** gate, pitch (1 V per octave), índice, relación and feedback
- **MIDI** over USB, and on the serial port (not tested with a device yet)
- **Live web page** that shows the panel for the current engine, and lets you pick sounds
- **Printable overlays** for the panel, in Spanish and English: [`overlay/`](overlay)
- **Safe to unplug:** the system is read-only, and only your sounds are written. Do not unplug it while saving one

## Install
Download the card image from the Releases page, write it to a spare microSD and put it in the MOSTRO. The internal storage is not touched.
Full steps: [INSTALL.md](INSTALL.md).

## CV inputs: what voltage they expect
All of them work from **0 to 5 V** and need the MOSTRO's own supply: they do not work on USB power alone.

| Jack | What it does | Range |
|---|---|---|
| **gate** | Plays a note while it is high | On above about 2.9 V. Best is 0 V off and 5 V on |
| **pitch** | Picks the note, 1 V per octave, rounded to the semitone | 0 V = C1, 1 V = C2 ... 5 V = C6 |
| **índice, relación, feedback** | Move the control around its knob | 2.5 V = where the knob is, 5 V = maximum, 0 V = a quarter of the knob |

- Many modules send more: gates of 8 or 10 V, or LFOs from −5 to +5 V. Use an attenuator, plus an offset if the signal goes below 0 V.
- An empty jack changes nothing. A steady voltage near 1.1 V on índice, relación or feedback is read as an empty jack.

## Live web page
1. Connect the MOSTRO to a computer with the **USB** cable and wait about two minutes after switching it on.
2. Open **http://192.168.7.2:8080** in a browser. Type `http`, not `https`. It needs no internet and no password.
3. You will see the panel for the current engine, the knobs moving and the voltage at each CV jack.
4. The **Presets** button opens the list of sounds. The ← and → keys step through them.

If it does not open, check that the USB cable carries data and is not charge-only. It has been tested from Linux, not yet from Windows or macOS.
If your computer loses internet when the MOSTRO is connected, give your Wi-Fi priority: the MOSTRO provides no internet.

## Before you use it
- It has been tested on **one** MOSTRO. The CV tuning was measured on that unit.
- Keep the CV jacks between **0 and 5 V**, with the MOSTRO's own supply connected. The real limit is not known.
- There is no warranty.

## Build and test
On the board, or on a Linux computer to test only (needs gcc, make, python3 with numpy):

    make test && ./test check
    python3 tools/make_tables.py
    cd tools && python3 check_controls.py && python3 check_cv.py

`make mostro` builds the synth itself, on the board. How everything works, pin by pin: [docs/TECHNICAL.md](docs/TECHNICAL.md).

## Credits and licence
The firmware is free software under the **GNU General Public License, version 3**: see [LICENSE](LICENSE). If you share a changed version, share its source too.

This is a new program. It contains no code from the [original firmware](https://gitlab.com/vega.rafael/mostro/mostro-c) by Rafael Vega and Jaime Aranguren, which was used only to confirm the wiring.
