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
- Init system: plan in docs/init.md, R0 and R1 done; R2 done; soak, no-cable boot and poweroff (#228) passed; R3 (modprobe, #229) done, in boot_b; 15-min soak on #229 not run (deferred 2026-12-30); after old images are dropped, remove the insmod path and trim the module lists in the services. Without a cable /lynx/init waits 20 s for a USB host (W=20 with UFS root): do not block the boot (needs a new kernel). Boot is ~4 s slower with the services in a row (rc_parallel not tried).
- Poweroff works with #228 (docs/init.md, "Poweroff"); #228 is in boot_b since 2026-12-30 10:03. Left: (1) after a cold start from slot b the bootloader trains the DRAM again (10.9 s, black screen, "saving ddr training data"; not after Android on slot a): why it does not reuse saved data on slot b is unknown, harmless; (2) unused syscon-poweroff node in the slot b DTB (vkb-227), harmless; (3) poweroff with the cable in not tested; (4) send the rtc-s5m change upstream.
- DEV shell on TCP port 23: closed on Wi-Fi 2026-12-30 (listens on 10.15.19.2, peer 10.15.19.1 only; /lynx/init the same from the next kernel build). Still no password for the host on USB: replace by SSH with a key, then remote access over Wi-Fi is possible again.
- UFS care (soldered: a worn-out chip means a dead board): health 2026-12-30 eol 0x01, life A 0x02 (10-20 % used), B 0x01, critical_health 0. Read `/sys/bus/platform/devices/14700000.ufs/health_descriptor` now and then; no write-heavy tests on UFS, use NFS or tmpfs; no power cut tests with the root mounted rw.
- Kernel slab (SUnreclaim) grows 1.4 to 1.9 MB per 15 min soak: leak or cache? Check with a longer run.
- Phone UI (2026-12-30): Phosh 0.59 runs by hand (udev, seatd, phoc) on the system Mesa (26.3.2 + G710, docs/gpu.md). Open: autostart, start script into dev/rootfs, run as a normal user, then the own Rust shell (Smithay + Slint). `apk upgrade`/`apk fix` of mesa overwrites our build: rerun the install, drop it once Alpine ships Mesa 27.0.
- Wi-Fi did not join after the boot of 2026-12-30 15:14 (#229): scan sees 13 APs, wpa_state stays SCANNING, no ath11k errors. Cause not checked (saved network out of reach?).
- Own shell: docs/ui.md. step 1 (1a, 1b) passed; steps 2-3 built; step 4: done: screen off, keyboard, launcher, lock screen; 15-min soak 2026-12-31 clean but nearly idle (screen on once, about 90 s), in-use soak 07:05-07:20 clean (screen on about half of it, apps opened, no crash or GPU/kernel errors); licence not decided. Keyboard: no auto-show on text fields (Vietnamese Telex: see below); symbols page, Ctrl+C and swipe home with it open not confirmed by hand.
- Phosh (2026-12-30): after pressing the power button the screen goes off and never comes back. Noted only, not investigated (user's call).
- Charging stops at about 86 % (2026-12-31): charger "Full" at FV 4.30 V (driver default, no monitored-battery), battery at 4.25 V. Raising it needs the lynx battery limits (docs/power-thermal.md); not decided.
- dmesg "maxtcpc: dummy supplies not allowed (id=vbus)" + "Failed to get vbus regulator handle" at boot and on cable plug/unplug: no OTG boost regulator (vbus) in DT/driver, so the phone cannot power USB devices (host mode). Charging and the USB gadget work.
- lynx-ui.log has a few libinput "event processing lagging behind" (30-50 ms) from runs before the launcher; cause not looked into.
- Launcher: app list is read at start only (restart the service after installing apps); no closing from home, no search, no ordering, no mark on running apps.
- Lock screen PIN (wanted later, 2026-12-31): the lock is swipe-only. Needs a place to set and store the PIN (hashed); it is no protection while the USB shell on port 23 is open without a password.
- Quick panel (2026-12-31): pull, brightness, close, over an app and the first Power off tap checked by
  hand; a real power off and restart from the panel not yet. Not there: Wi-Fi/Bluetooth switching and
  network choice; Bluetooth shows only the rfkill switch, not whether the adapter is powered;
  brightness is not kept across boots (not checked).
- Vietnamese input (2026-12-31), checked by hand in Terminal only (words, Del, EN); other apps not. Known: "uơ" (thuở, huơ) cannot be typed,
  "uow" always gives "ươ"; tone placement is the old style only; VI/EN is not kept across restarts.

## Material 3 Expressive UI: not done yet

- The font is installed by hand on the phone, not by a script.
- Colours are fixed, not generated from the wallpaper.
- App search and notifications: not in the shell, so not drawn.
- Wi-Fi/Bluetooth tiles switch the radio with rfkill: test reconnection after
  switching back on. The state is not kept over a reboot. Apps run as the same
  user as the shell, so they can switch the radios too.
- Localisation (English first).

## Notifications: not done yet

- No pop-up, sound or vibration; nothing on the lock screen.
- Tapping one dismisses it; it does not open the app (actions are ignored).
- No icons; only the newest five are shown (no scrolling, no "clear all").
- They are lost when lynx-ui restarts.
- Apps of the same user can read or fake notifications (no sandbox).
