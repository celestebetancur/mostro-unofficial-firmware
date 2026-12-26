#!/bin/bash
# Remove what the MOSTRO does not use from Debian. Run on the board, then reboot:
#   sudo ./install-clean-debian.sh            sudo ./install-clean-debian.sh --undo   (switches the services back on)
# Works on a locked system. Only the microSD's system partition changes: never the presets, /boot or the internal eMMC.
# Deliberately kept, although unused: ufw, git and cloud-guest-utils, because the package that sets up USB depends on
# them, and systemd-timesyncd, which stops the clock (there is no battery) from jumping years back.
# ROOT exists for rehearsals on a copy.
set -euo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin LC_ALL=C
trap '' HUP PIPE
say() { echo "$*" || true; }
stop() { say "$1"; exit 1; }
R=${ROOT:-/media/root-ro}; LIVE=no; [ -n "${ROOT:-}" ] || LIVE=yes
OFF="cron.service e2scrub_reap.service e2scrub_all.timer fstrim.timer logrotate.timer apt-daily.timer
 apt-daily-upgrade.timer dpkg-db-backup.timer getty@tty1.service networking.service systemd-resolved.service
 systemd-pstore.service keyboard-setup.service console-setup.service ufw.service"
PURGE="ti-pru-cgt-v2.3 firmware-atheros firmware-libertas firmware-brcm80211 firmware-realtek firmware-ti-connectivity
 bb-wl18xx-firmware bb-wlan0-defaults git-lfs nginx nginx-common libnginx-mod-http-fancyindex packagekit packagekit-tools
 cockpit-bridge cockpit-packagekit cockpit-system cockpit-ws bluez bluetooth hostapd iwd avahi-daemon avahi-utils
 libnss-mdns unattended-upgrades apt-listchanges reportbug python3-reportbug btrfs-progs man-db manpages doc-debian
 debian-faq wamerican tasksel tasksel-data task-english task-ssh-server command-not-found apt-file usb-modeswitch
 usb-modeswitch-data wireguard-tools build-essential g++ g++-12 libstdc++-12-dev bison flex bb-beagle-flasher
 software-properties-common pipx python3-pip-whl python3-setuptools-whl python3-venv python3.11-venv"
KEEP="bb-usb-gadgets generic-sys-mods bb-customizations openssh-server sudo systemd systemd-sysv udev systemd-timesyncd
 dbus overlayroot cryptsetup initramfs-tools busybox kmod python3 gcc make libc6-dev device-tree-compiler i2c-tools
 gpiod libasound2 ufw git cloud-guest-utils e2fsprogs dosfstools apt dpkg"

if [ $LIVE = yes ]; then
    [ "$(id -u)" = 0 ] || stop "Run it with sudo. Nothing was changed."
    [ "$(findmnt -no FSTYPE /)" = overlay ] || stop "This expects a locked MOSTRO. Nothing was changed."
    [ "$(findmnt -no SOURCE $R)" = /dev/mmcblk0p3 ] || stop "The system is not on the microSD. Nothing was changed."
fi
# inside CMD...: run in the real system, in a private set of mounts that disappears afterwards
inside() {
    unshare -m sh -c 'R=$1; shift; for d in proc sys dev; do mount --rbind /$d "$R/$d"; done
        exec chroot "$R" env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin HOME=/root LC_ALL=C TERM=dumb SYSTEMD_OFFLINE=1 \
        DEBIAN_FRONTEND=noninteractive "$@"' sh "$R" "$@"
}
installed() { inside dpkg-query -W -f '${Package} ${db:Status-Status}\n' "$@" 2>/dev/null | awk '$2=="installed"{print $1}' | sort -u || true; }
sums() { (cd "$R" && find boot etc/ssh -type f ! -path 'boot/firmware/*' -exec sha256sum {} + ; sha256sum etc/fstab etc/sudoers etc/systemd/network/{usb,eth}0.network
    grep -HE '^(root|debian|sshd|messagebus|systemd-[a-z]*):' etc/passwd etc/shadow) 2>/dev/null | sort -k2 | sha256sum; }

# ---- checks, before anything changes ----
cat "$R/var/lib/dpkg/status" > /dev/null
W=$(mktemp -d); LOG=$W/log; MOUNTED=no; POLICY=$R/usr/sbin/policy-rc.d; CONF=$R/etc/initramfs-tools/update-initramfs.conf
finish() {
    rc=$?
    [ ! -f $W/policy ] || rm -f "$POLICY"
    [ ! -f $W/conf ] || cat $W/conf > "$CONF"
    [ $rc = 0 ] || { tail -n 25 $LOG 2>/dev/null || true; say "The clean-up did not finish (error $rc)."; }
    sync
    if [ $MOUNTED = yes ]; then
        cp $LOG "$R/var/log/mostro-clean.log" 2>/dev/null || true; sync
        mount -o remount,ro $R 2>/dev/null || say "The card stays writable until the reboot."
    fi
    rm -rf $W
}
trap finish EXIT
: > $LOG

if [ "${1:-}" != --undo ]; then
    ASK=$(installed $PURGE); WANT=$(installed $KEEP)
    [ -n "$WANT" ] || stop "Could not read the package list. Nothing was changed."
    if [ -n "$ASK" ]; then
        inside apt-get -s purge $ASK > $W/sim 2>> $LOG || stop "The package check failed. Nothing was changed."
        awk '$1=="Purg"||$1=="Remv"{print $2}' $W/sim | sed 's/:.*//' | sort -u > $W/will
        X=$(comm -13 <(echo "$ASK") $W/will); [ -z "$X" ] || stop "It would also remove: $X. Nothing was changed."
        ! grep -q '^Inst' $W/sim || stop "It would install packages. Nothing was changed."
    fi
    [ ! -e "$POLICY" ] || stop "$POLICY already exists. Nothing was changed."
fi

if [ $LIVE = yes ]; then
    systemctl stop mostro mostro-web mostro-usb-midi nginx iwd avahi-daemon.socket avahi-daemon cockpit.socket \
        unattended-upgrades cron 2>/dev/null || true
    MOUNTED=yes; mount -o remount,rw $R
fi
if [ "${1:-}" = --undo ]; then
    inside systemctl enable $OFF >> $LOG 2>&1; say "Services are back on. Reboot to apply."; exit 0
fi

# ---- 1. services ----
A=$(df -k --output=used "$R" | tail -1); sums > $W/before
say "1/4 Switching off services"
for u in $OFF; do inside systemctl disable $u >> $LOG 2>&1 || stop "Could not switch off $u."; done
# ---- 2. packages; the boot image made for the lock must not be rebuilt, and nothing may start meanwhile ----
if [ -n "$ASK" ]; then
    say "2/4 Removing $(echo "$ASK" | wc -l) packages. This takes several minutes: do not unplug."
    printf '#!/bin/sh\nexit 101\n' > "$POLICY"; chmod 755 "$POLICY"; touch $W/policy
    cp "$CONF" $W/conf; sed -i 's/^update_initramfs=.*/update_initramfs=no/' "$CONF"
    grep -q '^update_initramfs=no' "$CONF" || stop "Could not protect the boot image."
    inside dpkg --configure -a >> $LOG 2>&1
    inside apt-get -y -q purge $ASK >> $LOG 2>&1 || stop "Removing packages stopped early. Run this again before rebooting."
fi
# ---- 3. files nobody uses: old logs, downloads, and device trees for kernels that are not installed ----
say "3/4 Removing old logs and unused files"
inside apt-get clean >> $LOG 2>&1
rm -rf "$R"/var/log/journal/* "$R"/opt/source/dtb-6.* "$R"/opt/source/dtb-7.*
# ---- 4. everything that matters must still be there ----
say "4/4 Checking what is left"
[ "$(installed $KEEP)" = "$WANT" ] || stop "A needed package is missing. Do not reboot; send this message."
[ -z "$(installed $PURGE)" ] || stop "Some packages were not removed."
[ -z "$(inside dpkg --audit 2>&1)" ] || stop "The package list is not clean. Do not reboot; send this message."
sums > $W/after; cmp -s $W/before $W/after || stop "A startup file changed. Do not reboot; send this message."
for u in ssh systemd-networkd bb-usb-gadgets mostro mostro-web mostro-usb-midi; do
    [ "$(inside systemctl is-enabled $u.service 2>/dev/null)" = enabled ] || stop "$u is not enabled. Do not reboot; send this message."
done
sync; B=$(df -k --output=used "$R" | tail -1)
say "Debian cleaned: $(( (A-B)/1024 )) MB freed. Reboot to apply."
