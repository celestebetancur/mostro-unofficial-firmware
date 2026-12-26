#!/bin/sh
# Show the MOSTRO as "MOSTRO" over USB, so its MIDI port is easy to find. Run on the board, then reboot:
#   sudo ./install-usb-name.sh
# Works locked or unlocked. The previous script is kept in ~/mostro/usb-midi.before-name. ROOT exists for dry runs.
set -eu
cd "$(dirname "$0")"; T=${ROOT:-}
sh -n system/mostro-usb-midi
if [ -z "$T" ]; then
    [ "$(id -u)" = 0 ] || { echo "Run it with sudo. Nothing was changed."; exit 1; }
    if [ "$(findmnt -no FSTYPE /)" = overlay ]; then
        T=/media/root-ro
        trap 'sync; mount -o remount,ro /media/root-ro || echo "The card stays writable until the reboot."' EXIT
        mount -o remount,rw /media/root-ro
    fi
fi
F=$T/usr/local/sbin/mostro-usb-midi
[ -f "$F" ] || { echo "USB MIDI is not installed. Nothing was changed."; exit 1; }
[ -e usb-midi.before-name ] || cp "$F" usb-midi.before-name
install -m 755 system/mostro-usb-midi "$F.new"; sync; mv "$F.new" "$F"; sync
cmp system/mostro-usb-midi "$F" || { echo "It was not written correctly."; exit 1; }
echo "USB name installed. Reboot to apply."
