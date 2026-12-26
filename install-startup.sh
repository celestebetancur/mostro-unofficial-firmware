#!/bin/sh
# Start the synth early at power-on, add USB MIDI and serve the live overlay page. Run on the board, then reboot:
# sudo ./install-startup.sh          Undo: sudo ./install-startup.sh --remove
set -eu
cd "$(dirname "$0")"; U=/etc/systemd/system; B=/usr/local/sbin
if [ "${1:-}" = --remove ]; then
    systemctl disable mostro.service mostro-usb-midi.service mostro-web.service || true
    systemctl stop mostro.service mostro-web.service || true
    rm -f $U/mostro.service $U/mostro-usb-midi.service $U/mostro-web.service $B/mostro-prepare $B/mostro-usb-midi
    systemctl daemon-reload; echo "Removed. Reboot to finish."; exit 0
fi
[ -x ./mostro ] || { echo "Build it first with: make mostro"; exit 1; }
[ -x /usr/bin/bb-start-usb-gadgets ] || { echo "Unexpected USB setup. Nothing changed."; exit 1; }
install -m 755 system/mostro-prepare system/mostro-usb-midi $B/
systemctl disable mostro.service 2>/dev/null || true        # drops the old start point
install -m 644 system/mostro.service system/mostro-usb-midi.service system/mostro-web.service $U/
systemctl daemon-reload
systemctl enable mostro.service mostro-usb-midi.service mostro-web.service
sync; echo "Installed. Reboot to apply."
