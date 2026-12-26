#!/bin/sh
# Make the MOSTRO safe to unplug. Run on the board, then reboot:
#   sudo ./install-safe-unplug.sh             lock the system, keep presets on their own partition
#   sudo ./install-safe-unplug.sh --unlock    make the system writable again (presets stay where they are)
#   ./install-safe-unplug.sh --check          only look
# The system partition becomes read-only and temporary writes go to memory. The microSD's 512 MB swap partition is
# reformatted to hold the MOSTRO folder. The internal eMMC is never touched. ROOT, SD and DATA exist for dry runs.
set -eu
cd "$(dirname "$0")"; HERE=$(pwd)
ROOT=${ROOT:-}; SD=${SD:-mmcblk0}; DATA=${DATA:-/dev/${SD}p2}; SYSDEV=/dev/${SD}p3; FLAG=overlayroot=tmpfs:recurse=0
# Debian's own boot image lacks tools the lock needs, so a tested one with them is installed (see system/mostro-lock-hook).
KV=${KV:-$(uname -r)}; IMG=$ROOT/boot/initrd.img-$KV; NEW=system/initrd-lock-$KV.img
# These would rewrite a locked partition (the first one is required by the whole boot) or fill the memory with updates.
SKIP="bbbio-set-sysconf apt-daily apt-daily-upgrade"
stop() { echo "$1 Nothing was changed."; exit 1; }
run() { [ -n "$ROOT" ] && echo "dry run: $*" || "$@"; }
label() { blkid -p -o value -s LABEL "$DATA" 2>/dev/null || true; }
kind() { blkid -p -o value -s TYPE "$DATA" 2>/dev/null || true; }
# set_flag FILE on|off: edit the one cmdline= line, checking the result before replacing the file
set_flag() {
    [ "$(grep -c '^cmdline=' "$1")" = 1 ] || return 1
    sed -E '/^cmdline=/ s/ overlayroot=[^ ]*//g' "$1" > "$1.new"
    [ "$2" = off ] || sed -i "/^cmdline=/ s/\$/ $FLAG/" "$1.new"
    want=0; [ "$2" = off ] || want=1
    [ "$(grep -c '^cmdline=.* overlayroot=' "$1.new" || true)" = $want ] || return 1
    [ "$(wc -l < "$1")" = "$(wc -l < "$1.new")" ] || return 1
    chown --reference="$1" "$1.new"; sync "$1.new"; mv "$1.new" "$1"; sync
}
locked=no; [ -z "$ROOT" ] && [ "$(findmnt -no FSTYPE /)" = overlay ] && locked=yes

if [ "${1:-}" = --unlock ]; then
    B=$ROOT/boot
    if [ $locked = yes ]; then B=/media/root-ro/boot; mount -o remount,rw /media/root-ro; fi
    set_flag $B/uEnv.txt off || { echo "Could not edit uEnv.txt"; exit 1; }
    if [ $locked = yes ]; then sync; mount -o remount,ro /media/root-ro || true; fi
    echo "Unlocked. Reboot to apply."; exit 0
fi

# ---- checks, before anything changes ----
[ $locked = no ] || stop "Already locked."
if [ -z "$ROOT" ]; then
    [ "$(findmnt -no SOURCE /)" = $SYSDEV ] || stop "The system is not running from $SYSDEV."
    [ "$(cat /sys/block/$SD/device/type)" = SD ] || stop "$SD is not a microSD card."
    [ -b "$DATA" ] || stop "$DATA is missing."
    grep -qw overlay /proc/filesystems || stop "The kernel has no overlay support."
fi
[ -f "$ROOT/usr/share/initramfs-tools/scripts/init-bottom/overlayroot" ] || stop "overlayroot is not installed."
[ "$(grep -c '^cmdline=' $ROOT/boot/uEnv.txt)" = 1 ] || stop "uEnv.txt is not as expected."
[ -f "$IMG" ] || stop "No boot image for kernel $KV."
[ -f "$NEW" ] && sha256sum -c --quiet "$NEW.sha256" || stop "The new boot image for kernel $KV is missing or damaged."
[ -x "$HERE/mostro" ] || stop "Build the synth first."
K=$(kind); L=$(label)
if [ "$L" = MOSTRODATA ]; then echo "Partition $DATA already holds the MOSTRO folder. It will be kept."; fresh=no
elif [ "$K" = swap ]; then echo "Partition $DATA is swap space and will be reformatted."; fresh=yes
else [ "${1:-}" = --check ] && [ "$(id -u)" != 0 ] && [ -z "$K" ] && { echo "Partition type needs root to read. The other checks passed."; exit 0; }
    stop "$DATA holds '$K', not swap."; fi
[ "${1:-}" != --check ] || { echo "All checks passed."; exit 0; }
[ -n "$ROOT" ] || [ "$(id -u)" = 0 ] || stop "Run it with sudo."

# ---- 1. the MOSTRO partition ----
if [ $fresh = yes ]; then
    run swapoff "$DATA" 2>/dev/null || true
    if [ -n "$ROOT" ]; then mkfs.ext4 -q -F -L MOSTRODATA -m 0 -E lazy_itable_init=0,lazy_journal_init=0 -d "$HERE" "$DATA"
    else
        mkfs.ext4 -q -F -L MOSTRODATA -m 0 -E lazy_itable_init=0,lazy_journal_init=0 "$DATA"
        M=$(mktemp -d); mount -t ext4 "$DATA" "$M"; cp -a "$HERE/." "$M/"; sync
        diff -r "$HERE" "$M" -x lost+found || { umount "$M"; echo "The copy does not match. The system was not locked."; exit 1; }
        umount "$M"; rmdir "$M"
    fi
    e2fsck -fn "$DATA" > /dev/null 2>&1 || { echo "The new partition failed its check. The system was not locked."; exit 1; }
fi

# ---- 2. system files ----
[ -e $ROOT/etc/fstab.before-lock ] || cp -p $ROOT/etc/fstab $ROOT/etc/fstab.before-lock
sed -E -e "\\#^/dev/${SD}p2[[:space:]]+none[[:space:]]+swap#s/^/# now the MOSTRO folder: /" \
    -e "\\#^/dev/${SD}p1[[:space:]]+/boot/firmware#s/defaults/defaults,ro/" -e 's/defaults,ro(,ro)+/defaults,ro/' $ROOT/etc/fstab > $ROOT/etc/fstab.new
[ "$(wc -l < $ROOT/etc/fstab)" = "$(wc -l < $ROOT/etc/fstab.new)" ] || { echo "Could not edit fstab. The system was not locked."; exit 1; }
chmod 644 $ROOT/etc/fstab.new; mv $ROOT/etc/fstab.new $ROOT/etc/fstab
mkdir -p $ROOT/usr/local/sbin; install -m 755 system/mostro-prepare $ROOT/usr/local/sbin/
for u in $SKIP; do                            # skipped only while locked, so unlocking brings them back
    d=$ROOT/etc/systemd/system/$u.service.d; mkdir -p "$d"
    printf '[Unit]\nConditionKernelCommandLine=!overlayroot\n' > "$d/mostro-lock.conf"
done
./install-fast-logs.sh > /dev/null             # logs in memory, or the lock slows every start
run systemctl daemon-reload

# ---- 3. the boot image, keeping the original beside it ----
mkdir -p $ROOT/etc/initramfs-tools/hooks; install -m 755 system/mostro-lock-hook $ROOT/etc/initramfs-tools/hooks/mostro-lock
[ -e "$IMG.before-lock" ] || { cp -p "$IMG" "$IMG.before-lock"; sync "$IMG.before-lock"; }
cp "$NEW" "$IMG.new"; chmod 644 "$IMG.new"; sync "$IMG.new"
cmp "$NEW" "$IMG.new" || { rm -f "$IMG.new"; echo "The boot image did not copy correctly. The system was not locked."; exit 1; }
mv "$IMG.new" "$IMG"; sync

# ---- 4. the lock itself, last ----
[ -e $ROOT/boot/uEnv.txt.before-lock ] || cp -p $ROOT/boot/uEnv.txt $ROOT/boot/uEnv.txt.before-lock
set_flag $ROOT/boot/uEnv.txt on || { echo "Could not edit uEnv.txt. The system was not locked."; exit 1; }
sync; echo "Locked. Reboot to apply."
