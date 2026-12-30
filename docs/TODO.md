# Not done yet

Keep this current: every item that is left open goes here (updated 2026-12-30).

## Wi-Fi / Bluetooth (docs/wifi-bt.md)
- W4 Bluetooth: DTS written (UART18, BT_EN), not run yet. Left: load
  bluetooth/btqca/hci_uart, firmware qca/hpbtfw21.tlv + hpnv21.bin from the
  vendor image, address from the DT (chosen/config/bt_addr), pairing and soak;
  BT_DEV_WAKE (gpp16-3) and BT_HOST_WAKE (gpa6-6) are not used yet
- W5 power saving
- ath11k firmware crash on driver removal (cause unknown); suspend untested
- why the WLAN boot ROM needs the AoC running is unknown

## Boot and userspace
- slot b is not marked successful: each normal boot uses one of 3 tries
  (devinfo byte 53, 0x04 -> 0x06, after a backup; postponed while the kernel changes)
- /lynx/init is still PID 1 and chroots; OpenRC runs inside (docs/init.md)
- phone UI

## Kernel
- seamless 60/90 Hz switch (needs a DRM core change); 90 Hz drops frames under
  heavy memory load (MIF clock not managed)
- no charging on default-USB Type-C ports; intermittent USB enumeration
- power saving not measured on battery; suspend untested; CPU C2 idle
- touch stays powered with the display off; fbdev buffer contiguous
- slab grew 1.4 MB in a 15 min display soak (check in a longer one)
- UFS supplies not described; HSI0/AOC/EH power domains
- Vulkan untested

## Upstream
- nothing sent to LKML yet: split 0001 by topic, remove DEV comments, rebase on
  7.5-rc1, dtzpc nodes need clocks, upstream the Mesa G710 line
- DEV imports to rework: Trusty/GSA/AoC, kthread_set_per_cpu export

## Later
vibrator, fingerprint, NFC, GPS, audio and sensors (AoC), modem, camera
- Bluetooth: autostart, address and scan work. Left:
  - pairing: postponed on 2026-12-30, not tried yet; easiest with the iPhone 11 or the laptop
  - 15 min soak together with Wi-Fi, after pairing
  - audio, after AoC audio works
- Kernel #225 (Bluetooth options, see wifi-bt.md) is in boot_b. Not tested yet: an RFCOMM, BNEP, HIDP or UHID device.
- AoC: "unsupported sensor power list" and "dmic power list" and "failed to register acpm aoc reset callback" in dmesg, not looked at yet.
- Debug finding: rmmod hci_uart during a stuck firmware download crashed once and blocked the reboot (seen with a debug btqca only).
- Wi-Fi: once joined only 21.6 s after boot (usually ~10.6 s), maybe a missed first scan, not proven; not seen in the 9 boots after. boot.sh logs time marks now.
- Init system: plan in docs/init.md, R0 and R1 done; R2 done, #226 is in boot_b; soak passed; left there: no-cable boot, poweroff. R3 open. Boot is ~4 s slower with the services in a row (rc_parallel not tried).
- Kernel slab (SUnreclaim) grows 1.4 to 1.9 MB per 15 min soak: leak or cache? Check with a longer run.
