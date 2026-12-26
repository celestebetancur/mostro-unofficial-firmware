#!/bin/bash
# Write the shareable MOSTRO image to a spare microSD in this computer's USB card reader, then read it back to check.
#   sudo tools/write_card.sh
# ERASES THE CARD. Refuses built-in disks, cards over 64 GB, and a card that already holds a MOSTRO system.
# FAKE=file writes to a file instead, for testing.
set -euo pipefail
stop() { echo "$1"; exit 1; }
REL="$(cd "$(dirname "$0")/../.." && pwd)/release"
IMG=$(ls -1 "$REL"/mostro-firmware-*.img.xz | tail -1); SUM=${IMG%.img.xz}.sha256
(cd "$REL" && sha256sum -c --quiet "$SUM") || stop "The image file is damaged. Nothing was written."
BYTES=$(xz --robot -l "$IMG" | awk '$1=="totals"{print $5}')
if [ -n "${FAKE:-}" ]; then DEV=$FAKE; SIZE=$(stat -c %s "$DEV")
else
    [ "$(id -u)" = 0 ] || stop "Run it with sudo. Nothing was written."
    C=(); for d in /sys/block/sd*; do [ "$(cat $d/removable)" = 1 ] && [ "$(cat $d/size)" -gt 0 ] && readlink -f $d | grep -q /usb && C+=("/dev/${d##*/}"); done
    [ ${#C[@]} = 1 ] || stop "Found ${#C[@]} USB cards; there must be exactly one. Nothing was written."
    DEV=${C[0]}; SIZE=$(blockdev --getsize64 $DEV)
    [ "$SIZE" -le 64000000000 ] || stop "$DEV is larger than 64 GB, so it may not be the spare card. Nothing was written."
    for p in $(lsblk -lnpo NAME $DEV | tail -n +2); do
        [ "$(blkid -c /dev/null -o value -s LABEL $p || true)" != MOSTRODATA ] || stop "This card already holds a MOSTRO system and maybe your sounds. Nothing was written."
        ! findmnt -n $p > /dev/null || umount $p || stop "Close whatever is using the card and try again."
    done
fi
[ "$SIZE" -ge "$BYTES" ] || stop "The card is too small. Nothing was written."
echo "This ERASES everything on this card:"; [ -n "${FAKE:-}" ] || lsblk -o NAME,SIZE,FSTYPE,LABEL,MODEL $DEV
read -rp "Type ERASE to continue: " a; [ "$a" = ERASE ] || stop "Nothing was written."
echo "Writing $((BYTES/1000000)) MB. Leave the card in until it says Done."
xz -dc "$IMG" | dd of="$DEV" bs=4M iflag=fullblock conv=fsync,notrunc status=progress
echo "Checking the card"
[ -n "${FAKE:-}" ] || blockdev --flushbufs $DEV
A=$(xz -dc "$IMG" | sha256sum); B=$(head -c "$BYTES" "$DEV" | sha256sum)
[ "$A" = "$B" ] || stop "The card does not match the image. Try again, or try another card."
echo "Done: the card matches the image. You can take it out."
