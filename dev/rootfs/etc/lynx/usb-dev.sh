#!/bin/sh
# DEV: USB helpers: kernel log on ttyGS1, network on usb0, shell on TCP port 23.
# The gadget itself is set up by /lynx/init.
log() { echo "LYNX: $*" > /dev/kmsg; }
HOST=$(sed -n 's/.*lynx\.nfsroot=\([^: ]*\):.*/\1/p' /proc/cmdline)

( stty -F /dev/ttyGS1 raw -echo
  while true; do cat /dev/kmsg > /dev/ttyGS1 2>/dev/null; sleep 1; done ) &

# shell over TCP: the host runs `nc 10.15.19.2 23`. There is no password, so listen
# on the usb0 address only and take only the host as peer: the address alone can also
# be reached through wlan0.
F=/dev/shfifo; rm -f $F; mkfifo -m 600 $F
( while true; do
	/bin/sh -l -i < $F 2>&1 | /lynx/busybox nc -l -s 10.15.19.2 -p 23 ${HOST:-10.15.19.1} > $F
	sleep 1
  done ) &

# keep the address on usb0 (it can be lost when the link re-enumerates) and log
# changes of the USB state
prev=configured
while true; do
	if [ -e /sys/class/net/usb0 ] && ! ifconfig usb0 | grep -q 10.15.19.2; then
		ifconfig usb0 10.15.19.2 netmask 255.255.255.0 up
		[ -n "$HOST" ] && route add default gw $HOST metric 1000
	fi
	st=$(cat /sys/class/udc/*/state)
	[ "$st" = "$prev" ] || log "udc: $prev -> $st"
	prev=$st
	sleep 2
done
