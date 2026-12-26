#!/bin/sh
# Enable the MOSTRO audio, display bus and MIDI UART on the Debian microSD.
# Run on the board: sudo ./install-audio.sh          Undo: sudo ./install-audio.sh --remove
# Never touches the internal eMMC. BOOT can be overridden for a dry run.
set -eu
BOOT=${BOOT:-/boot}; K=$(uname -r); NAME=MOSTRO-AUDIO-00A0.dtbo
ENV=$BOOT/uEnv.txt; DIR=$BOOT/dtbs/$K/overlays
cd "$(dirname "$0")"
[ -f "$ENV" ] && [ -d "$DIR" ] || { echo "Unexpected boot layout. Nothing changed."; exit 1; }
if [ "$BOOT" = /boot ]; then
    case $(findmnt -no SOURCE /) in /dev/mmcblk0p*) ;; *) echo "Root is not the microSD. Nothing changed."; exit 1;; esac
    [ "$(cat /sys/block/mmcblk0/device/type)" = SD ] || { echo "mmcblk0 is not an SD card. Nothing changed."; exit 1; }
fi
if [ "${1:-}" = --remove ]; then
    sed -i "/^uboot_overlay_addr4=$NAME\$/d" "$ENV"; rm -f "$DIR/$NAME"; sync
    echo "Removed. Reboot to apply."; exit 0
fi
if grep -q '^uboot_overlay_addr4=' "$ENV" && ! grep -q "^uboot_overlay_addr4=$NAME\$" "$ENV"; then
    echo "uboot_overlay_addr4 is already in use. Nothing changed."; exit 1
fi
[ -f "$ENV.before-mostro" ] || cp -p "$ENV" "$ENV.before-mostro"
cp "$NAME" "$DIR/$NAME"
grep -q "^uboot_overlay_addr4=$NAME\$" "$ENV" || printf '\nuboot_overlay_addr4=%s\n' "$NAME" >> "$ENV"
sync; echo "Installed. Reboot to apply."
