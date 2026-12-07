# First mainline boot (Phase 0 exit / Phase 1 start)

Goal: boot mainline with `dts/gs201-lynx.dts`, no rootfs. Expected result: kernel panics
("Unable to mount root fs"), reboots after 5 s (`panic=5`).

## 1. Toolchain and source (Gentoo)
    sudo crossdev -t aarch64-unknown-linux-gnu
    git clone --depth=1 https://github.com/torvalds/linux ~/src/linux
    # mkbootimg: AOSP system/tools/mkbootimg (Python), put it in PATH

## 2. Add the DT to the tree
    D=~/src/linux/arch/arm64/boot/dts/exynos/google
    cp dts/gs201.dtsi dts/gs201-lynx.dts "$D"/
    sed -i 's/gs101-raven.dtb/gs101-raven.dtb \\\n\tgs201-lynx.dtb/' "$D"/Makefile

## 3. Configure
    cd ~/src/linux
    make O=../out-lynx ARCH=arm64 defconfig
    ARCH=arm64 scripts/kconfig/merge_config.sh -O ../out-lynx ../out-lynx/.config \
        ~/google-lynx-linux/configs/lynx.config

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

## Results
| Date | Image | Screen | oem dmesg reset reason | LAST KMSG | Notes |
|------|-------|--------|------------------------|-----------|-------|