#!/bin/sh
# DEV: start OpenRC inside the chroot; run by /lynx/init, which stays PID 1.
# Services: /etc/init.d/lynx-*, runlevels: /etc/lynx/enable-services.sh
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
[ -e /etc/lynx/noauto ] && exit 0
for r in sysinit boot default; do openrc --nocolor $r; done
echo "LYNX-BOOT: done" > /dev/kmsg
