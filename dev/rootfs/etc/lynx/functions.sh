# DEV: helpers for the lynx-* services
# Modules: /lib/modules/<release>/ with modprobe (dev/tools/boot-modules.sh);
# kernels before #229: /lib/lynx-modules/<build number>/ with insmod.
M=/lib/lynx-modules/$(uname -v | sed 's/^#\([0-9]*\).*/\1/')
AOC=/sys/bus/platform/devices/181d0000.aoc

log() { echo "LYNX-BOOT: $*" > /dev/kmsg; }

load() {
	for m in "$@"; do
		grep -q "^$(echo $m | tr - _) " /proc/modules && continue
		if [ -e /lib/modules/$(uname -r)/modules.dep ]; then
			modprobe $m
		else
			insmod $M/$m.ko
		fi || { log "loading $m failed"; return 1; }
	done
}

# in the chroot of /lynx/init the kernel sees this root under /newroot
firmware_path() {
	[ /proc/1/root/etc -ef /etc ] ||
		echo -n /newroot/lib/firmware > /sys/module/firmware_class/parameters/path
}

# wait_for SECONDS COMMAND...: until the command works
wait_for() {
	n=$1; shift
	until "$@" >/dev/null 2>&1; do
		[ $n -gt 0 ] || return 1; sleep 1; n=$((n - 1))
	done
}
