#!/bin/sh
# DEV: mount the export as soon as the host is there
N=$(sed -n 's/.*lynx\.nfsroot=\([^ ]*\).*/\1/p' /proc/cmdline)
[ -n "$N" ] || exit 0
# in the chroot of /lynx/init the initramfs does this
[ /proc/1/root/etc -ef /etc ] || exec sleep 2147483647
grep -q ' /mnt/pc ' /proc/mounts && exit 0
mkdir -p /mnt/pc
until /lynx/busybox mount -t nfs -o vers=3,nolock,proto=tcp,addr=${N%%:*} "$N" /mnt/pc 2>/dev/null; do
	sleep 2
done
mount --bind /mnt/pc/var/tmp /var/tmp
echo "LYNX: nfs $N mounted on /mnt/pc" > /dev/kmsg
exec sleep 2147483647	# the service stays "started" until it is stopped
