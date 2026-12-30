#!/bin/sh
# DEV: runlevel default; nothing starts with /etc/lynx/noauto or lynx.noauto
[ -e /etc/lynx/noauto ] && exit 0
grep -q lynx.noauto /proc/cmdline && exit 0
/sbin/openrc --nocolor default
echo "LYNX-BOOT: done" > /dev/kmsg
