# First mainline boot (Phase 0 exit / Phase 1 start)

Goal: boot mainline with `dts/gs201-lynx.dts`, no rootfs. Expected result: kernel panics
("Unable to mount root fs"), reboots after 5 s (`panic=5`).

## 1. Toolchain and source (Gentoo)
    sudo emerge --ask --oneshot llvm-core/lld   # clang cross-compiles natively (LLVM=1)
    git clone --depth=1 https://github.com/torvalds/linux ~/src/linux
    # mkbootimg: AOSP system/tools/mkbootimg (Python), put it in PATH

## 2. Add the DT to the tree
    D=~/src/linux/arch/arm64/boot/dts/exynos/google
    cp dts/gs201.dtsi dts/gs201-lynx.dts "$D"/
    sed -i 's/gs101-raven.dtb/gs101-raven.dtb \\\n\tgs201-lynx.dtb/' "$D"/Makefile

## 3. Configure
    cd ~/src/linux
    make O=../out-lynx ARCH=arm64 LLVM=1 defconfig
    ARCH=arm64 scripts/kconfig/merge_config.sh -m -O ../out-lynx ../out-lynx/.config \
        ~/google-lynx-linux/configs/lynx.config
    make O=../out-lynx ARCH=arm64 LLVM=1 olddefconfig

## 4. Build and pack
    cd ~/google-lynx-linux
    KSRC=~/src/linux \
    DTB=~/src/out-lynx/arch/arm64/boot/dts/exynos/google/gs201-lynx.dtb \
        scripts/build-kernel.sh

## 5. Boot (no flash)
    adb reboot bootloader
    fastboot boot ~/src/out-lynx/boot-lynx.img

## 6. Collect results
- Screen: does fbcon show kernel log? (tests the 0xfac00000 framebuffer assumption)
- Back to bootloader (hold Vol-Down while it reboots): `fastboot oem dmesg`, record
  Reboot Info and any `[PSTORE]` line.
- Boot Android, `adb bugreport`, check LAST KMSG (ramoops test).
- If ABL rejects the image: try `HDR=4` (boot header v4) and record the error.

## Procedure for every test boot
1. Build; `fastboot boot` only if the build succeeded (`&&`).
2. Note what the screen does and the timing.
3. When Android is back: `adb bugreport ~/br-<run>.zip`, extract
   `awk '/------ LAST KMSG/,/was the duration of .LAST KMSG/'` to `~/lastkmsg-<run>.txt`.
4. Read the log before changing anything.

## Results
| Date | Image | Screen | oem dmesg reset reason | LAST KMSG | Notes |
|------|-------|--------|------------------------|-----------|-------|
| 2026-12-07 | - | - | - | - | DT compiles cleanly (`make exynos/google/gs201-lynx.dtb`, LLVM=1, no warnings) |
| 2026-12-07 | header v2 + DTB, LLVM=1 | black, then back to fastboot | 0xcafe (stale), mode 0xfc Bootloader (stale) | "No kernel logs" (ABL wiped ramoops, as predicted) | ABL accepts `fastboot boot`; kernel ran and reset; next: DSS panic hook |
| 2026-12-08 | v2 + DTB, Image.gz, DSS hook, panic=5 | black, back to fastboot | 0xcafe (stale) | No kernel logs | DSS hook had no visible effect |
| 2026-12-08 | v2 + DTB, Image.gz, panic=0 | back to fastboot | 0xcafe | - | still resets -> reset is not kernel panic path |
| 2026-12-08 | v2 + DTB, Image (raw), panic=0 | back to fastboot after 3-5 s | - | - | same; next: compare with stock factory boot.img |
| 2026-12-08 | minimal kernel, WTCON=0 for cl0/cl1 in head.S + spin, HDR=4, AVB footer | **stays on Google logo forever** | - | - | **Mainline kernel runs on Pixel 7a.** Blockers: AVB footer + APC early watchdog |
| 2026-12-08 | defconfig, keep ABL WTCON, reload WTDAT/WTCNT=0xffff, HDR=4, panic=5 | hung on logo, no reset (stopped by long press, 0xcccc) | 0xcccc | No kernel logs | INVALID: kernel build failed (gs201-dss-dev.c missing <linux/delay.h>), the old WTCON=0 image was booted
| 2026-12-08 | forced-WDT-reset marker at top of gs201_fbprobe_early (WTDAT=WTCNT=0x100) | logo ~4 min, black, Android | 0xcbea WDT (timing unchanged) | (pending) | Marker NOT hit. Pending: verify symbol in System.map, cmdline survives ABL, and calibrate marker at head.S |
| 2026-12-08 | forced-WDT marker in setup_machine_fdt invalid-DT path (no earlycon) | logo ~4 min | 0xcbea WDT | ABL only | Marker NOT hit: either DT is valid, or kernel dies before setup_machine_fdt. Switch to bisection: marker at __primary_switch (pre-MMU) |
| 2026-12-08 | forced-WDT marker at start of __primary_switch (pre-MMU) | reset almost immediately | (pending bugreport) | | Everything before MMU enable is OK (record_mmu_state, idmap, init_kernel_el, __cpu_setup). Culprit is between __enable_mmu and parse_early_param |
| 2026-12-08 | marker in early_map_kernel just before map_kernel() | logo ~4 min | 0xcbea WDT | | Not hit: culprit in map_fdt / BSS clear / feature override / LVA-LPA2 / kaslr_early_init |
| 2026-12-08 | marker in early_map_kernel after init_feature_override | logo ~4 min | 0xcbea WDT | | Not hit: culprit in map_fdt / BSS memset / fdt_path_offset+init_feature_override |
| 2026-12-08 | marker in early_map_kernel right after map_fdt (before BSS memset) | reset almost immediately | | | map_fdt OK. Culprit: BSS memset (0xD1000 past Image file end, image_size 0x29c0000) or DT parse (/chosen + feature override) |