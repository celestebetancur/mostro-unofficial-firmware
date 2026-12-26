#!/bin/sh
# Keep the system log in memory, so a locked MOSTRO starts faster. Run on the board, then reboot:
#   sudo ./install-fast-logs.sh            sudo ./install-fast-logs.sh --remove
# With the lock on, tidying 143 MB of old logs through the overlay held up every start by about 12 s.
# Works locked or unlocked. Old logs on the microSD are left alone. ROOT exists for dry runs.
set -eu
T=${ROOT:-}
if [ -z "$T" ]; then
    [ "$(id -u)" = 0 ] || { echo "Run it with sudo. Nothing was changed."; exit 1; }
    if [ "$(findmnt -no FSTYPE /)" = overlay ]; then
        T=/media/root-ro
        trap 'sync; mount -o remount,ro /media/root-ro || echo "The card stays writable until the reboot."' EXIT
        mount -o remount,rw /media/root-ro
    fi
fi
F=$T/etc/systemd/journald.conf.d/zz-mostro.conf
if [ "${1:-}" = --remove ]; then rm -f "$F"; sync; echo "Removed. Reboot to apply."; exit 0; fi
mkdir -p "${F%/*}"
printf '# MOSTRO: log to memory only\n[Journal]\nStorage=volatile\nRuntimeMaxUse=8M\n' > "$F.new"
chmod 644 "$F.new"; sync "$F.new"; mv "$F.new" "$F"; sync
grep -q '^Storage=volatile$' "$F" || { echo "The setting was not written."; exit 1; }
echo "Fast logs installed. Reboot to apply."
