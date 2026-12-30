#!/bin/sh
# DEV: put the services into their runlevels. Run once in the root.
# Packages: openrc busybox-openrc dbus-openrc bluez-openrc wpa_supplicant-openrc
for s in devfs procfs sysfs cgroups udev udev-trigger udev-settle; do rc-update add $s sysinit; done
for s in hostname bootmisc loopback sysctl seedrng syslog; do rc-update add $s boot; done
for s in killprocs mount-ro savecache; do rc-update add $s shutdown; done
for s in lynx-nfs lynx-gpu lynx-aoc lynx-bt lynx-wlan lynx-dhcp dbus seatd bluetooth wpa_supplicant; do
	rc-update add $s default
done
