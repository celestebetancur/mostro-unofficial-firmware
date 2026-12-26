#!/bin/bash
# Copy the whole MOSTRO microSD to one compressed file on this computer. The card is only read.
#   sudo tools/backup_card.sh
# Put it back on a card of the same size or larger (this erases that card; replace sdX):
#   zstd -dc FILE.img.zst | sudo dd of=/dev/sdX bs=4M conv=fsync status=progress
# FAKE=file reads a file instead of a card, for testing.
set -euo pipefail
stop() { echo "$1"; exit 1; }
OUT="$(cd "$(dirname "$0")/../.." && pwd)/card-backup"
if [ -n "${FAKE:-}" ]; then DEV=$FAKE; SIZE=$(stat -c %s "$DEV"); OUT=${FAKE_OUT:?}
else
    [ "$(id -u)" = 0 ] || stop "Run it with sudo. Nothing was done."
    P=$(blkid -c /dev/null -t LABEL=MOSTRODATA -o device || true)
    [ -n "$P" ] || stop "No MOSTRO card found. Put it in the reader and try again."
    [ "$(echo "$P" | wc -l)" = 1 ] || stop "More than one MOSTRO card found. Leave only one."
    DEV=/dev/$(lsblk -no PKNAME "$P"); SIZE=$(blockdev --getsize64 $DEV)
    findmnt -nro SOURCE / /home | grep -q "^$DEV" && stop "That is this computer's own disk."
    for m in $(lsblk -lnpo NAME $DEV | tail -n +2); do ! findmnt -n "$m" > /dev/null || umount "$m" || stop "Close whatever is using the card and try again."; done
fi
mkdir -p "$OUT"; [ "$(df --output=avail -B1 "$OUT" | tail -1)" -gt $SIZE ] || stop "Not enough free space in $OUT."
F="$OUT/mostro-card-$(date +%Y%m%d-%H%M).img.zst"; umask 077
trap 'rm -f "$F.part" "$F.sum"' EXIT
echo "Reading $DEV, $((SIZE/1000000000)) GB. Leave the card in until it says Done."
dd if="$DEV" bs=4M iflag=fullblock status=progress | tee >(sha256sum > "$F.sum") | zstd -q -T0 -3 -o "$F.part"
for i in 1 2 3 4 5 6 7 8 9 10; do [ -s "$F.sum" ] && break; sleep 1; done
echo "Checking the copy"
read -r A _ < "$F.sum"; read -r B N < <(zstd -dc "$F.part" | tee >(wc -c > "$F.n") | sha256sum); sleep 1; N=$(cat "$F.n"); rm -f "$F.n"
[ "$A" = "$B" ] && [ "$N" = "$SIZE" ] || stop "The copy does not match the card. Run it again."
mv "$F.part" "$F"; echo "$A  whole card, uncompressed" > "${F%.zst}.sha256"
[ -z "${SUDO_USER:-}" ] || chown -R "$SUDO_USER:" "$OUT"
echo "Done: $F ($(du -h "$F" | cut -f1))"
