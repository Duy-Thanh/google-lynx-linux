#!/bin/sh
# DEV: first thing after the switch of the root, before OpenRC, so that the phone
# can be reached over USB whatever happens to the services
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
echo "LYNX: init of the root is PID 1" > /dev/kmsg
hostname -F /etc/hostname
mkdir -p /dev/pts; mount -t devpts devpts /dev/pts 2>/dev/null
setsid /etc/lynx/usb-dev.sh </dev/null >/dev/null 2>&1 &
