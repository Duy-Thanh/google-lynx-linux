# Init system: OpenRC (survey 2026-12-30)

## Now
- PID 1 is `/lynx/init` (busybox sh) in the initramfs. It mounts the root on /newroot
  and chroots; `/etc/lynx/boot.sh` starts GPU, AoC, Bluetooth and Wi-Fi.
- It also runs things that must not get lost: feeding both watchdogs (60 s), the USB
  gadget (ACM shell, kernel log, NCM), 10.15.19.2 on usb0, the USB link monitor, the
  UFS -> NFS root fallback, NFS /mnt/pc and /var/tmp.
- The root (Alpine 3.25, 559 MB) has no openrc: /sbin/init is busybox, /etc/inittab
  already calls /sbin/openrc, no runlevels, no /lib/modules, /run and /tmp are on disk,
  root has no password. Kernel: CGROUPS, DEVTMPFS, TMPFS, VT are on.
- Every boot does an ext4 journal recovery, the root is never unmounted (R2 fixes it).
- Many packages are pinned by hash in /etc/apk/world.

## Steps
- R0 DONE 2026-12-30: root saved as /srv/lynx/backup/rootfs-20261230.tar.gz on the PC
  (341 MiB, 1251 of 1251 entries, spot check by unpacking, .sha256 beside it; readable by
  root only, it holds the Wi-Fi password: never into git). `apk fix bash`: no error left.
- R1 DONE 2026-12-30: OpenRC inside the chroot, /lynx/init stays PID 1 and calls
  /etc/lynx/boot.sh, which only runs `openrc sysinit|boot|default`. Files in
  dev/rootfs/etc: init.d/lynx-{gpu,aoc,bt,wlan,dhcp}, conf.d, lynx/functions.sh,
  lynx/enable-services.sh (runlevels), fstab. Order: gpu, aoc, bt, wlan, wpa, dhcp.
  6 of 6 normal boots: all services started, Wi-Fi, BT, GPU fine, /run on tmpfs, reg.sh
  fine. Killed wpa_supplicant and udhcpc come back by themselves (link after 6 s).
  Address at ~16 s (was ~12 s): the services start one after the other.
  "modprobe: can't change directory to /lib/modules" at boot is harmless until R3.
  Back: /etc/lynx/boot.sh.pre-openrc on the phone (or /etc/lynx/noauto: nothing starts).
- R2 DONE 2026-12-30, FLASHED to boot_b (#226): with `lynx.init=1` on the command line
  /lynx/init moves /proc, /sys, /dev and its tools (tmpfs on /lynx) into the root and
  switch_roots to busybox init (/etc/inittab). early.sh starts the USB helpers before
  OpenRC, so shells and network over USB do not depend on any service; lynx-nfs mounts the
  export. `lynx-reboot [bootloader]` = clean reboot (last.sh passes the mode on).
  Results: 7 of 7 with a clean reboot before each: GPU, Wi-Fi, BT, all services started,
  no ext4 recovery any more (clean unmount), address at 16 to 18 s, fastboot 16 to 18 s after
  `lynx-reboot bootloader`; service kill/restart test and reg.sh fine.
  15 min soak PASSED (display 60/90 Hz, UFS, NFS, Wi-Fi, BT): 27 rounds, 135 of 135
  display power-offs, 1800 of 1800 pings, no failed service, no new errors, max 46 C.
  Unreclaimable slab grew 1.9 MB in that time (1.4 MB in the display soak): look at it.
  No-cable boot PASSED 08:25 (button reboot): GPU, AoC, BT, Wi-Fi up by themselves,
  associated at 35 s; USB (ACM, usb0, TCP shell) came back on replug. ~20 s slower
  because /lynx/init waits 20 s for a USB host before switch_root (TODO).
  poweroff works from #228 on (see "Poweroff"). Not tested: a hanging service.
  Kernel #226 = build/b1/boot-226-init.img. Without lynx.init=1 (#225) all is as in R1.
- R3 Modules in /lib/modules/<release> with modprobe. Build #229 (2026-12-30),
  flashed to boot_b 10:30:
  - scripts/build-kernel.sh puts the build number in the release
    (7.4.0-lynxN-...), so each image has its own module directory.
  - dev/tools/boot-modules.sh KSRC OUT DEST builds the 40 modules, strips debug
    info (74 MB -> 6 MB) and runs depmod; copy DEST/lib/modules/<release> to
    /lib/modules/ on the phone.
  - functions.sh uses modprobe there; older kernels still use insmod from
    /lib/lynx-modules/<build> (checked with #228).
  - No eudev and no coldplug: nothing is hot-plugged, and automatic probing
    could load Wi-Fi/BT before the AoC. The services keep their full module
    lists for the insmod path.
  - Passed: GPU, AoC, Wi-Fi, BT, services, reg.sh. Not tested: on-demand load
    by the kernel itself (request_module), soak.

## Watch out
- No getty on tty1-6: root has no password, and nothing can be typed there yet.
- A hard NFS mount can block shutdown when the cable is out: unmount lazily, before
  the network stops.
- The kernel sees the root under /newroot until R2, so the firmware path stays set.
- `/lynx/rebootto bootloader` and the nc / ttyGS0 shells must work after every step.

## Done when
10 of 10 normal boots with GPU, Wi-Fi, Bluetooth, touch, reg.sh; reboot and poweroff
work with and without the cable; 15 min soak.

## Poweroff
Up to #227 the phone started again by itself after `poweroff`, also without the cable.
- Cause: WTSR_EN in the RTC of the S2MPG12 (reg 0x03 = 0x0f). With it the PMIC takes
  the loss of power hold for a reset. The Android driver sets it too, but clears it in
  its shutdown (rtc-s2mpg12.c); mainline rtc-s5m did not.
- Proof: #226 with only that bit cleared by a test module stayed off. PWRONSRC (PMIC
  reg 0x0c) then reads 0x01 (power key); after the restarts by itself it read 0x80.
- Fix: rtc-s5m clears SMPL_EN, WTSR_EN and COLDRST_EN in a power-off prepare handler,
  for the S2MPG12 only. The bit is set again at the next boot.
- #228, cable out: stayed off until the power key was held.
- Really off, checked with `fastboot oem dmesg` after a poweroff from Linux (WTSR_EN
  cleared by the test module) and from Android, cable out: same PWRONSRC, OFFSRC, RST_STAT
  and "Reboot reason: 0xffffffff - Power/Hard Reset".
- The next start is slow (BL2 step MT:6 10.9 s, 0.15 s after Android), black screen until
  then: the bootloader trains the DRAM again ("saving ddr training data" in its log). Seen
  on slot b; the Android comparison ran on slot a. Not a fault of the shutdown.
- UFS is shut down cleanly: a test module read the state in the power-off prepare step,
  device in PowerDown mode (3) and link off (0).
- syscon-poweroff (#227, as on gs101) did not help and is not needed: removed.
