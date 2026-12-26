# MOSTRO firmware: technical notes

Written while building it, from measurements on one MOSTRO. To install it, see [INSTALL.md](../INSTALL.md).

Runs from the Debian microSD on kernel 5.10-ti. It does not use or change the internal eMMC.
This is a new engine, not a recovery of the original one.

## Hardware

| Part | Connection | Status |
| --- | --- | --- |
| TLV320AIC3104 codec | I2C2 0x18, McASP0, 24.576 MHz clock gated by GPIO1_27 | Working. Melody heard at the output, 48 kHz |
| Balanced output (TRS) | Codec line pair, LOP/LOM | Working. Set to +3 dB by the synth; the chip's default is -23.5 dB. `tools/line_level.py` shows or changes it |
| Headphone output | Codec HPLOUT/HPROUT | Working, at the chip's default -23.5 dB |
| 11 knobs | 8 on AIN2 through a multiplexer (P8_27, P8_28, P8_29), 3 on AIN4, 5, 6 | Matched to labels, see src/panel.h |
| 13 buttons, 12 keys | GPIO, active low | Matched to labels, see src/panel.h |
| 11 LEDs | GPIO | Working, seen blinking |
| 7-segment display | Expander at I2C1 0x20, from a Barebox comment | Working. Port A is the left digit, port B the right, wired differently (src/panel.h) |
| Serial MIDI | UART4 at 31250 baud, /dev/ttyS4 | Opens at the right speed. Not tested with a MIDI device |

## Playing it

`./mostro` runs the synth. This is a new design guided by the panel labels, not the original behaviour.

- escala + key picks one of 12 scales: chromatic, major, minor, dorian, phrygian, lydian, mixolydian, locrian,
  harmonic minor, major pentatonic, minor pentatonic, blues. tono + key picks the root note.
- ruta steps through each destination, then all, then none.
- LFO cantidad is zero in the centre. Right runs free, left restarts on each note.
- gliss fully left is polyphonic (12 voices, 16 in FM). Anywhere else is mono with glide.
- rec/play records notes, then plays them in a loop, then stops.
- guardar + and - step through 400 presets, 00 to 99 in four banks (see below). With tap held they move by 10, with
  escala and tono held by a whole bank.
- Holding + and - together for 1 s saves: `--` means saved and read back correctly, `Er` means it failed or the user bank is full.
- tap twice sets the tempo.
- Turning any knob shows its position on the display, 0 to 99, and the preset number comes back about a second later.
- Hold tap and turn eco: how long the echo repeats (the display shows 0 to 99). It is saved with the sound. Built-in sounds have none set, and
  then the repeats follow the echo amount. After letting go, the amount stays until eco is turned again by 3%.

LFO route lights: índice is P9_21 (0/3) and relación P9_22 (0/2), corrected after the real panel lit 2, 1, 3, 4.
LED polarity is assumed active high. If the lights are inverted, start with `LED_INVERT=1 ./mostro`.

## Banks and engines

| Dots on the display | Bank | Slots (file numbers) |
| --- | --- | --- |
| none | Built-in synths | 0 to 99 |
| right | 00 to 49 Granular, 50 to 99 Wavetable | 100 to 199 |
| both | Your sounds | 200 to 299 |
| left | Two engines at once: 00 anthems, 20 acid, 35 leads, 50 basses, 65 pads, 80 plucks, 90 wild | 300 to 399 |

Built-in sounds are part of the program and are never overwritten. Saving a tweaked built-in sound puts it in the first free
user slot and moves there. Saving from a user slot replaces that sound; on an empty one (blinking number) it saves there.
Files are presets/200.bin to 299.bin. Sounds saved by older versions are moved there by `tools/move_old_presets.sh`,
with the originals kept in presets-old/.

Hold escala and tono together and press a key to choose an engine. It jumps to that engine's first preset.

| Key | Engine | Built-in slots |
| --- | --- | --- |
| C | Trance | 00 to 11 |
| C# | Acid | 12 to 23 |
| D | Hoover | 24 to 29 |
| D# | Reese | 30 to 35 |
| E | Sync | 36 to 41 |
| F | Strings | 42 to 46 |
| F# | Organ | 47 to 51 |
| G | Choir | 52 to 57 |
| G# | Fold | 58 to 62 |
| A | Noise | 63 to 67 |
| A# | Drums | 68 to 73 |
| B | FM | 74 to 99 |
| octava - | Granular | 00 to 49, right dot |
| octava + | Wavetable | 50 to 99, right dot |

Granular: relacion is the position in the sound, feedback the grain size, tap + G the source (1 to 8 built in, 9 is the last
1.4 s played on another engine, which is not stored with a preset), tap + A the spray. It has no audio input.
Wavetable: relacion moves through the table, tap + G picks one of 8 tables. Both need tables.bin next to the program;
`python3 tools/make_tables.py` rebuilds it. Names are in src/presets.h.
`python3 tools/check_presets.py` on a computer levels the sounds, compares them and writes presets-demo.wav.
`python3 tools/check_banks.py` (after check_controls.py) checks that saving never changes a built-in sound.

Two engines (left dot): the main sound brings the arpeggio, chord, gate, pump, drive, delay, reverb and tempo, and the second one
plays the same notes. Each has 8 voices. Knobs move both and keep the distance between them, buttons switch both, volumen
and eco are shared. tap + G is the balance: 1 main, 5 both, 9 second. A tweaked one is saved whole in the user bank (file version 6,
older files still load). They are at the end of src/presets.h.
`python3 tools/check_patches.py` plays all 300 built-in sounds over the keyboard and lists stuck notes, silence and clipping.

In every engine except FM: indice is the filter, relacion the engine's own shape control, feedback the resonance, env cantidad
opens the filter. In Acid, ataque is accent and gliss is slide time. FM keeps the panel's printed meaning.

Chords 8 and 9 follow the scale and root: in C major the keys give C, Dm, Em, F, G, Am, Bdim. Chromatic and major pentatonic use the major
scale, minor pentatonic and blues the minor one. With an arpeggio on, these two spread the chord over it (the fixed chords do not), and an
acid pattern plays them along the line. Checked with `tools/check_chords.py`.

Hold tap and press a key (the display shows the value):

| Key | Function | Key | Function |
| --- | --- | --- | --- |
| C | Chord, 0 to 9: off, minor, major, fifth, octave, 2 octaves, minor 7, low fifth, in scale, in scale 7th | F# | Delay rhythm, 1 to 8: 1/4, 1/2, 3/4, 1, 1.5, 2, 1/3, 2/3 beats |
| C# | Arpeggio, 0 to 7. In Acid: pattern, 0 is off, 9 is random | G | Number of saws. Acid: new random pattern. Granular: source. Wavetable: table. Two engines: balance |
| D | Latch | G# | Drive, 0 to 4 |
| D# | Gate, 0 to 7 | A | Noise, 0 to 4. Acid: pattern length. Granular: spray |
| E | Pump, 0 to 4 | A# | BPM down, hold to repeat |
| F | Reverb, 0 to 4 | B | BPM up, last two digits shown |

overlay/ has print-and-cut sheets for each engine in Spanish and English.

## MIDI

Receives on all channels and sends on channel 1, on both serial and USB. The original CC assignments are only partly known,
so this list is new: 7 volumen, 74 indice, 16 relacion, 3 feedback, 9 env cantidad, 78 ataque, 72 relajacion,
77 LFO cantidad, 76 frecuencia, 91 eco, 5 gliss, 13 sub, 14 amp, 17 sustain. Received only: notes with velocity,
pitch bend (2 semitones), 1 vibrato, 64 pedal, 120 and 123 all notes off. Bank select (CC 0, value 0 to 3) picks the bank for the next program change 0 to 99.
The makers' own numbers (branch `midi` of mostro-c) also work, receive only except 116: 101 volumen, 102 indice, 103 relacion, 104 feedback, 105 sub,
106 env ruta, 107 env cantidad, 108 amp, 109 ataque, 110 sustain, 111 relajacion, 112 LFO cantidad, 113 LFO sync, 114 LFO ruta, 115 eco,
116 repeats, 117 echo time up to 1.9 s, 118 gliss, 119 octave. Their code never handled them, so the ranges are ours. Their 120, the scale,
is left out because 120 means all sound off in the MIDI standard.

There is no MIDI clock and no thru between ports.

USB MIDI receive was tested from a computer: 109 of 109 bytes arrived with no overruns. USB send and serial are not yet
tested with another device. USB MIDI appears about 78 s after the kernel starts, later than the synth itself.

The USB device is named MOSTRO by `system/mostro-usb-midi`. `sudo ./install-usb-name.sh` updates that script, locked or not.

## Live overlay page

http://192.168.7.2:8080 shows the overlay of the engine that is playing, in its own color (FM is mustard). It follows the knobs,
lights, keys and display, and only looks: it cannot change the synth. The dot is the physical knob, the ring is the current sound.
`web/server.py` serves it; the synth sends its state to the local socket "mostro-web". Anyone on a network connected to the
board can open it. Colors are at the top of the script in web/index.html. After changing overlay/make_overlay.py, run
`python3 web/build_labels.py`. Measured with one screen open: 0.1% CPU and 13 MB. install-startup.sh starts it at power-on.

The Presets button (or a click on the display or the name) opens a menu of every sound with its number, name and type, a search and a filter
per type. The left and right arrow keys step through what is listed. Like the panel buttons, choosing one drops unsaved changes. The page asks
the server (POST /preset), which passes the number to the synth's local socket `mostro-cmd`; that is all a page can change, and anyone who can
open the page can do it. `tools/list_presets.py` writes the names of the built-in sounds to `web/presets.json`; update_board.sh runs it.
`tools/time_presets.py` measures how fast presets change from the page and over MIDI.

## Startup

The synth starts about 34 s after the kernel, down from 54 s. The kernel and its initial RAM disk take the first 18 s.
It now waits for systemd-remount-fs.service instead of local-fs.target, and starts 25 s after the kernel (measured). The initial RAM disk accounts for about 7 s and is left alone.

## Safe unplugging

`sudo ./install-safe-unplug.sh`, then reboot. The system partition is then read-only (overlayroot) and temporary writes go to memory.
The 512 MB swap partition of the microSD is reformatted to hold ~/mostro, presets included, so saving still works. Do not
unplug during a save, until two dashes have shown and gone. Changes outside ~/mostro are forgotten at power-off.
`sudo ./install-safe-unplug.sh --unlock` and a reboot make the system writable again, for updates; presets stay.
bbbio-set-sysconf and the apt-daily services are skipped while locked. The first would otherwise break the boot.

If it does not start, open the microSD's third partition on a Linux computer and remove `overlayroot=tmpfs:recurse=0` from the
`cmdline=` line of /boot/uEnv.txt. The originals are kept as uEnv.txt.before-lock and /etc/fstab.before-lock.
Tested on copies and with the board's own overlayroot script in a sandbox, not with real power cuts.

## Loudness

src/master.h is the last stage before the chip: 10 dB of gain and a limiter at 0.90 of full scale. On the 200 presets with
volumen at maximum it adds about 5 dB to a single note and 2 dB to a chord (median). It affects both outputs. Changing
MASTER_GAIN gives more or less.

## Engine measurements

48 kHz stereo, 32-sample blocks, 12 ms output buffer. CPU time on the board with every voice and effect running, sound only:
FM 18%, Trance 45, Acid 31, Hoover 45, Reese 33, Sync 31, Strings 32, Organ 43, Choir 46, Fold 34, Noise 35, Drums 27.
Later run, with the synth playing at the same time: Granular 38%, Wavetable 46%, next to Choir 44 and Trance 42.
The panel adds about 35%. Real-time priority is enabled only when started by the startup service.

## Updating the board

`tools/update_board.sh` on the computer backs up your sounds, copies, builds and restarts the synth. No password needed, works
with the lock on.

## Commands on the board, in ~/mostro

- `make test && ./test` builds, checks and benchmarks the engines. `./test check` or `./test cpu` runs one part
- `python3 tools/light_test.py` blinks the LEDs and display
- `make play_test && ./play_test 20` plays a quiet melody
- `python3 tools/watch_panel.py` names each control as it moves
- `sudo ./install-audio.sh` enables the codec, display bus and UART. Reboot to apply
- `sudo ./install-audio.sh --remove` undoes it
- `sudo ./install-startup.sh` starts the synth at power-on and adds USB MIDI. Reboot to apply. `--remove` undoes it
- `journalctl -u mostro` shows its log once it runs as a service

If the board does not start afterwards, open the microSD on a computer and delete the
`uboot_overlay_addr4` line from `/boot/uEnv.txt` on its third partition. The first copy is kept as `uEnv.txt.before-mostro`.

### Lock: boot image fix

The first locked boot ran unlocked: Debian's boot image has no `grep` and only a minimal `mount`, so its overlayroot
script gave up silently. `system/mostro-lock-hook` adds both, for that script alone. The installer puts the tested image
(`system/initrd-lock-<kernel>.img`, too big for this repository: the ready-made card image already has it, and `install-safe-unplug.sh` needs it) in `/boot` and keeps the original as `initrd.img-<kernel>.before-lock`.

- **Is it locked?** `findmnt /` must say `overlay`. If it says `ext4`, it is not safe to unplug.
- **It doesn't boot:** on the microSD's third partition, in `/boot`, replace `initrd.img-<kernel>` with the
  `.before-lock` copy and remove `overlayroot=tmpfs:recurse=0` from `cmdline=` in `uEnv.txt`.

### Startup with the lock

The lock first raised the synth's start from 25 s to 37 s: journald spent 13.4 s flushing its log through the overlay and
the synth waited for it. `sudo ./install-fast-logs.sh` keeps logs in memory (`--remove` undoes it). Logs are therefore lost at power-off.

### Debian clean-up
`sudo ./install-clean-debian.sh`, then reboot. It works on a locked system: it opens the card, switches off unused services, purges 57 packages
(TI's PRU compiler, WiFi and Bluetooth firmware, nginx, cockpit, avahi, manuals, C++...), deletes old logs and the device-tree sources of kernels
that are not installed, checks the result and locks the card again. `--undo` switches the services back on; packages would need the internet.
- Kept on purpose: ufw, git and cloud-guest-utils. Purging any of them also removes `generic-sys-mods` and `bb-usb-gadgets`, which set up USB.
- Kept on purpose: systemd-timesyncd, so the clock (no battery) does not jump years back.
- The boot image must not be rebuilt during the purge: it is the special one for the lock. The script blocks that and compares checksums.
- With systemd-resolved off, the board cannot look up internet names. `--undo` and reboot before using apt online.
- `gcc` and `make` stay, because the synth is built on the board.

### Backing up the card
On the computer, with the card in its reader: `sudo tools/backup_card.sh`. It only reads the card, checks the copy and saves it in `../card-backup`.
The command to put it back on a card is at the top of the script. The file holds the board's keys and password hash: keep it private.

### The original source
`../mostro-c` is a clone of gitlab.com/vega.rafael/mostro/mostro-c (GPL-3, 2020). No code from it is used here. What it confirms:
- All 25 button and key pins match `src/panel.h`. P8_35 (gpio 0/8) is a 13th key that "MOSTROv3" does not have.
- Its analog inputs 0, 1 and 2 are unused. By elimination they are AIN0, AIN1 and AIN3, and those turned out to be the CV jacks. It has no CV or gate code.
- It plays the left channel only and keeps the right one silent.
- Its MIDI branch maps CC 101 to 120: volume, index, ratio, feedback, sub, env destination, env amount, env to amp, attack, sustain, release,
  LFO amount, LFO sync, LFO destination, delay amount, delay feedback, delay time, glide, octave, scale.

### Checking the controls

`python3 tools/check_controls.py` (on a computer, about 15 s; then `check_echo.py` and `check_banks.py`) turns every knob, button, route and tap function in all 14
engines through the real firmware code and measures the change. It fails if something is dead that the overlays do not leave
blank, or if the tempo does not drive the arpeggios, acid patterns, gate, pump or delay.
Each preset stores its own BPM. The LFO and the looper run on their own time, not the BPM.

## Rear CV jacks
**The CV circuit only works with the MOSTRO's own supply connected.** On USB power alone the readings are meaningless and the firmware ignores the jacks.
Measured with the supply on, one jack at a time:

| Jack | Input | Empty | 0 V | 5 V |
|---|---|---|---|---|
| feedback | AIN0 | 3469 | 3862 | 2111 |
| índice | AIN3 | 3469 | 3863 | 2110 |
| relación | AIN1 | 3469 | 3864 | 2105 |
| gate | audio chip, left line input | -11050 | -16680 | -2450 |
| pitch | audio chip, right line input | -10250 | -15270 | -2047 |

- **índice, relación, feedback** move their control around the knob: 2.5 V leaves it where the knob is, 5 V takes it to its maximum and 0 V down to a quarter of the knob, so it never closes the filter completely (`with_cv()`). Never saved in a preset (`synth.cv`). An empty jack reads like 1.1 V,
  so a level that stays within 10 of 3469 (its noise is ±7) for .4 s counts as empty (`cv_jack()`).
- **gate and pitch** play notes like a key does, chords and arpeggios included, and go out as MIDI on channel 1 (`src/cvnote.h`). Gate is on above about 2.9 V.
  Pitch is 1 V per octave, 0 V is C1, 1 V is C2, rounded to semitones. Measured at whole volts only, and the input flattens out below 1 V, so notes between C1 and C2 are the least certain.
  Each of the two leaks into the other: gate moves the pitch reading by about 16 % (9 semitones for 5 V) and pitch moves gate by 22 %. `pitch_part()` and `gate_part()` undo it, from six held notes measured
  with the gate on and off. `tools/tap_cv.py` prints the exact readings while the synth plays. The first 40 CV notes after start are logged with their raw readings.
- The audio input's gain is 0 dB and its level -12 dB. The driver has no control for the level, so `line_level()` writes chip registers 19 and 22 and checks them every second.
- The web page shows the volts at each jack, `cv` in its live data: null without the supply, and null for an empty jack. On the rings of índice, relación and feedback, big dots run from the knob to where the CV has moved the control.
- `tools/check_cv.py` tests all of it. `tools/watch_all.py` logs all five jacks, but only while the synth is not using the audio input.

## Shareable image
`../release/` holds the clean card image and its `INSTALL.md`. It is built by `tools/make_image.py` from a private copy of the card in `../image-build/`:

    cd ../image-build && fakeroot python3 -I ../firmware/tools/make_image.py .

It leaves out login keys, passwords, logs, machine ids and saved sounds. Remote login is off until a public key is put in `SSH-KEY.TXT` (`image/mostro-access`).
Never share `../image-build/`, `../card-backup/` or the storage copies: they contain login keys.
