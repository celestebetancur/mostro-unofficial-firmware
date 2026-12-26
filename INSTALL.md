# MOSTRO: new firmware for the Outer Space Sounds synth

14 sound engines, 300 built-in sounds, 100 places for your own, five CV inputs, USB MIDI and a live web page.
Name and logo used with the permission of the founder, Rafa Vega.

It runs from a microSD card. The board's internal storage is not used or changed: take the card out and the board is as it was.

**Status:** this card image has been started and played on one MOSTRO. Reports from other units are welcome.

## What you need
- A MOSTRO with its BeagleBone Green
- A **spare** microSD card of 2 GB or more. Everything on it is erased
- [balenaEtcher](https://etcher.balena.io) on any computer

## Install
1. In balenaEtcher choose `mostro-firmware-20261226.img.xz`, choose the card, and flash. No need to unpack the file.
2. Switch the MOSTRO off and unplug its supply and USB.
3. Put the card in the BeagleBone, connect the MOSTRO's own supply, and switch it on.
4. The synth plays after about half a minute. USB MIDI appears after about a minute and a half.
5. With the USB cable connected to a computer, open http://192.168.7.2:8080 for the live panel.

To check the download first: `sha256sum -c mostro-firmware-20261226.sha256`

## Good to know
- **CV:** needs the MOSTRO's own supply. Keep every jack between 0 and 5 V. The tuning was measured on one unit, so yours may be slightly off.
- **Unplugging:** the system is locked against sudden power cuts. Wait a few seconds after saving a sound.
- **Your sounds** are saved on the card, in the bank with both dots lit.
- **Remote login (SSH) is off** and there is no password. To turn it on, paste your public SSH key into `SSH-KEY.TXT` on the card's BOOT drive.
- **Internet:** the MOSTRO needs none.

## Licences
- **MOSTRO firmware:** GNU General Public License, version 3 (see `LICENSE`). Its source code is in this project, and also on the card in `/home/debian/mostro`.
- **Debian 12 and the BeagleBoard kernel** on the card: each package under its own licence, in `/usr/share/doc`. Their source is at https://www.debian.org and https://github.com/beagleboard.
