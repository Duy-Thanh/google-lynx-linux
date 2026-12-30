#!/bin/sh
# DEV: load the modules that need an order, start Bluetooth, connect Wi-Fi. Run by /lynx/init.
# Modules: /lib/lynx-modules/<kernel build number>/ (dev/tools/boot-modules.sh)
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
[ -e /etc/lynx/noauto ] && exit 0
log() { echo "LYNX-BOOT: $*" > /dev/kmsg; }
B=$(uname -v | sed 's/^#\([0-9]*\).*/\1/')
M=/lib/lynx-modules/$B
[ -d $M ] || { log "no modules for kernel #$B"; exit 1; }
load() {
	for m in "$@"; do
		grep -q "^$(echo $m | tr - _) " /proc/modules && continue
		insmod $M/$m.ko || { log "insmod $m failed"; return 1; }
	done
}
bluetooth() {
	a=$(tr -d '\000' < /proc/device-tree/chosen/config/bt_addr | tr -d ':')
	echo "$a" | grep -qE '^[0-9A-Fa-f]{12}$' || { log "no BT address in the DT"; return 1; }
	i=0
	until timeout 5 btmgmt public-addr "$(echo "$a" | sed 's/../&:/g; s/:$//')" </dev/null |
			grep -q complete; do
		[ $i -lt 15 ] || { log "BT address not set"; return 1; }; sleep 1; i=$((i + 1))
	done
	mkdir -p /run/dbus
	# /run is on the disk here, so a pid file may be from the last boot
	pidof dbus-daemon || { rm -f /run/dbus/*; dbus-uuidgen --ensure; dbus-daemon --system; }
	/usr/lib/bluetooth/bluetoothd &
	log "Bluetooth started"
}
# the kernel sees this root under /newroot
echo -n /newroot/lib/firmware > /sys/module/firmware_class/parameters/path

load drm_exec gpu-sched drm_gpuvm panthor && log "GPU loaded"

# Wi-Fi: the WCN6855 boot ROM takes its firmware only with the AoC running
A=/sys/bus/platform/devices/181d0000.aoc
load trusty-core trusty-log trusty-ipc trusty-virtio gsa gs201-aoc-sysmmu mailbox-wc aoc_core || exit 1
i=0; while [ ! -e $A/firmware ] && [ $i -lt 20 ]; do sleep 1; i=$((i + 1)); done
echo aoc.bin > $A/firmware || { log "AoC firmware load failed"; exit 1; }
i=0; until grep -q '^Services : [1-9]' $A/services; do
	[ $i -lt 30 ] || { log "AoC did not start"; exit 1; }; sleep 1; i=$((i + 1)); done
log "AoC: $(head -n 1 $A/services)"

# Bluetooth: modules in order, the rest in the background. The controller has no address of its own: it
# stays unconfigured until it gets the one the bootloader passes in the DT.
if load pwrseq-qcom-wcn rfkill kpp ecc ecdh_generic bluetooth btqca btbcm hci_uart; then
	load rfcomm bnep hidp	# profiles, not in kernels before #225
	bluetooth >/dev/null 2>&1 &
fi

load pwrseq-qcom-wcn pci-pwrctrl-pwrseq phy-gs201-pcie pcie-gs201 \
	rfkill libarc4 ctr ccm gcm cfg80211 mac80211 ath mhi qrtr qrtr-mhi \
	qmi_helpers ath11k ath11k_pci || exit 1
i=0; while [ ! -e /sys/class/net/wlan0 ] && [ $i -lt 30 ]; do sleep 1; i=$((i + 1)); done
[ -e /sys/class/net/wlan0 ] || { log "no wlan0"; exit 1; }

# the real MAC address, as the bootloader passes it in the DT
mac=$(tr -d '\000' < /proc/device-tree/chosen/config/wlan_mac1 2>/dev/null | tr -d ':')
if echo "$mac" | grep -qE '^[0-9A-Fa-f]{12}$'; then
	ip link set wlan0 address "$(echo "$mac" | sed 's/../&:/g; s/:$//')" || log "MAC not set"
fi

[ -f /root/wpa.conf ] || { log "no /root/wpa.conf, not connecting"; exit 0; }
ip link set wlan0 up
log "wlan0 up"
wpa_supplicant -B -i wlan0 -c /root/wpa.conf >/dev/null || { log "wpa_supplicant failed"; exit 1; }
log "wpa_supplicant started"
# connecting takes 8 to 17 s; without a link udhcpc gives up and then waits 20 s
i=0; while [ "$(cat /sys/class/net/wlan0/carrier)" != 1 ] && [ $i -lt 40 ]; do sleep 1; i=$((i + 1)); done
log "wlan0 link $(cat /sys/class/net/wlan0/carrier)"
udhcpc -i wlan0 -b -A 3 -p /run/udhcpc.wlan0.pid >/dev/null 2>&1
log "done"
