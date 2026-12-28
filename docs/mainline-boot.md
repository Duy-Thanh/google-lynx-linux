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

> CORRECTION 2026-12-08: stopwatch shows a FAST WDT reset takes ~60-72 s until the logo
> disappears (command-mode panel holds the image; BL2 ~11 s; display re-init). Earlier
> bisection verdicts judged by eye ("hang" vs "immediate") are UNRELIABLE. Proven by
> stopwatch: control marker placed AFTER fdt_path_offset() fired (71.8 s), so
> fdt_path_offset does NOT hang. Bisection after __enable_mmu must be redone with a stopwatch
> and a measured real-hang baseline.

> LESSON: arm64 boot protocol — x0 = FDT PA, x1-x3 = 0 on entry. Any code placed before
> preserve_boot_args in primary_entry must not touch x0-x3.

`0x4f` đặt ở `vpanic()` là đúng chỗ.

**Build và boot**
```bash
cd ~/google-lynx-linux
EARLYCON="" HDR=4 EXTRA_CMDLINE="" \
KSRC=~/src/linux OUT=~/src/out-lynx \
DTB=~/src/out-lynx/arch/arm64/boot/dts/exynos/google/gs201-lynx.dtb \
	scripts/build-kernel.sh > ~/build.log 2>&1 && \
	grep -E 'init/main.o|kernel/panic.o|kernel/setup.o' ~/build.log && \
	strings -n 8 ~/src/out-lynx/boot-lynx.img | grep -m1 'console=ttySAC0' && \
	{ adb reboot bootloader 2>/dev/null; fastboot boot ~/src/out-lynx/boot-lynx.img; } || \
	tail -n 30 ~/build.log
```

**Get log**: 
```bash
mkdir -p ~/logs/run-main && cd ~/logs/run-main
adb wait-for-device
adb bugreport bugreport.zip && unzip -o -q bugreport.zip -d br
BR=$(ls -t br/bugreport-*.txt | head -1)
awk '/^------ LAST KMSG/,/was the duration of .LAST KMSG/' "$BR" > lastkmsg.txt
grep -a -nE 'Reboot mode|Reboot reason|RST_STAT' lastkmsg.txt
grep -a -c 'Linux version' lastkmsg.txt
```

## 7. Booting our DTB through ABL (B1)

What ABL does, measured 2026-12-28 from the DT it hands to Linux (debugfs `abl_fdt`):

- SoC DTB from `vendor_kernel_boot` (the one without `soc_id`), then the `dtbo` overlay whose
  board_id/board_rev match: 0x30506 / 0x10000 (MP 1.0). Result at 0xb4000000.
- `/chosen/bootargs` of the DTB comes first, then vendor_boot's cmdline and ABL's own arguments.
- ABL adds the `memory@...` nodes, the `pkvm_guest_firmware`, `sec_dram` and `sec_pt` carve-outs,
  initrd, `/chosen/plat` and `/chosen/config`.
- `/chosen/config` holds IMEIs, MAC addresses and serials: never commit an `abl_fdt` dump.
- A header v2 image (DTB inside, unsigned) with `fastboot boot` came back to fastboot; the
  reason is unknown, not pursued.

`lx dtbimg` packs `vendor_kernel_boot-lynx.img` and `dtbo-lynx.img` (offline). Test on slot b:
bl1, pbl, bl2, abl, bl31, tzsw, gsa, ldfw and dpm are byte-identical in both slots, and slot a stays as is.
Originals of slot b: `~/lynx-ws/firmware/slot-backup-20261228/`.

Result (2026-12-28):

- #146 on slot b: ABL accepted the images (`SOC DTB: index:0`, `DTBO match: id 0x30506`, `Starting
  Linux kernel`), then the boot hung until the APC watchdog. Reproduced on slot a without flashing by
  putting everything ABL adds into the built-in DTB (#147 hangs).
- Cause: `earlycon=exynos4210,0x10A00000`, which comes from the stock vendor_boot cmdline. Removing only
  that argument boots (#148); keeping it with CONFIG_SERIAL_SAMSUNG_CONSOLE off boots too (#149).
  Why: without `mmio32` the mainline driver uses byte accesses, which this UART does not take (gs101 is
  32-bit only too). It never hit us with the stock DT because that DTB's own bootargs start with
  `earlycon=exynos4210,mmio32,...` and a second earlycon is ignored. Proven by #151: stock argument kept,
  `earlycon=gs101,mmio32,0x10a00000` put in front, console option on: boots. All UART clocks were on.
- A bare `earlycon` in front does NOT help (#153, #156 hang): with CONFIG_ACPI_SPCR_TABLE it is deferred
  until after the other early parameters.
- UART node (CMU_PERIC0 read-only, usi_uart, serial_0): ttySAC0 is a working console (#152, #154).
  Full ABL cmdline + node + explicit mmio32 earlycon: OK on slot a (#158, emulated) and slot b (#159).
- #160: built-in DTB removed, `lx boot` only works with slot b active. The DT Linux got is in /sys/firmware/fdt.
- #150 on slot b boots with the DTB from ABL: 4 memory nodes, sec_dram/sec_pt/pkvm carve-outs, initrd.
- If slot b fails, the phone falls into slot b's Android kernel with our DTB, which hangs too; after its
  retries are used up ABL returns to slot a by itself. ABL's log of those boots is in
  `/sys/fs/pstore/console-ramoops-0` on the next Linux boot.

Restore slot b: `fastboot flash vendor_kernel_boot_b` / `dtbo_b` from the backup folder.
Back to Android: `fastboot set_active a && fastboot reboot`.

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
| 2026-12-08 | report (_text >> 16) & 0xff with tag 0x2100 | WDT | | ABL: "Reboot mode: 0x2100" | ABL prints >= 16 bits of SYSIP_DAT0. _text bits 23..16 = 0x00 |
| 2026-12-08 | report fdt PA via SYSIP_DAT0 | WDT | | ABL: "Reboot mode: 0x10070000" | ROOT CAUSE FOUND: fdt = 0x10070000 = WDT cl1 base. Our DEV watchdog block at the top of primary_entry used x0/x1 as scratch BEFORE preserve_boot_args, clobbering x0 (FDT pointer per arm64 boot protocol). All "early hang" results since the WDT hack were caused by this. Fix: use x9/x10 |
| 2026-12-08 | page-by-page BSS clear with per-page progress | WDT | | ABL: "Reboot mode: 0x828ef000" | Dies on the FIRST BSS page (0x828EF000). Next: plain store vs DC ZVA probe |
| 2026-12-08 | BSS probe: plain stores at 0x828ef000 / 0x82900000 / init_pg_end-8, then DC ZVA | WDT | | ABL: "Reboot mode: 0x3f3" | Plain stores to the whole BSS range work. A single DC ZVA on 0x828ef000 HANGS. memset (DC ZVA path) is the culprit, not the memory region |
| 2026-12-08 | halt at 0x43 (before rest_init) | fast reboot | RST_STAT PIN|PO, power on source 0x80, mode 0x0 | | Power-loss reset happens BEFORE rest_init |
| 2026-12-08 | halt at 0x40 (after setup_arch) | logo stays (spinning) | (pending: expect WDT, mode 0x40) | | setup_arch OK; culprit between setup_arch and rest_init |
| 2026-12-08 | halt at 0x40 (after setup_arch) | spins, WDT after ~4 min | [PRE] CLUSTER0_NONCPU_WDTRESET, mode 0x40 | | setup_arch fully OK |
| 2026-12-08 | halt at 0x42 (after console_init) | fast reboot | PIN|PO, power on source 0x80, mode 0x0 | | Power-loss reset happens between setup_arch and console_init. Suspect time_init -> of_clk_init binding mainline gs101 CMU drivers to the stock gs201 DT |
| 2026-12-08 | MCT disabled, no halt points, PSTORE_RAM on, syscon reboot drivers off | panic -> DSS WDT reset | [PRE] "Attempted to kill init! exitcode=0x00007f00", reason 0xbaba Kernel PANIC, mode 0x4f | **FULL Linux log in LAST KMSG** | MILESTONE: mainline 7.4-rc6 boots to userspace on Pixel 7a in ~0.57 s (stock DT+DTBO from ABL, Android initrd). Android /init exits 127 -> panic. gs201-dss-dev panic notifier works. CORRECTION: DRAM/ramoops DOES survive the WDT reset; earlier "DRAM wiped" conclusion was an artifact of the x0-clobber bugs |
| 2026-12-08 | (log review) | | | full Linux log | 8 CPUs up at EL2, PSCI 1.1, KVM nVHE OK, GICv3 960 SPIs, arch timer 24.576 MHz, 8 GiB, ramoops OK. ABL PREPENDS its own cmdline (earlycon, root=/dev/ram0, bootconfig, Android params) to ours. Android /init (magiskinit -> init) fails: no /proc/bootconfig, no selinuxfs. No console (no UART driver bound to stock DT). Next: own built-in initramfs, rdinit=/lynx/init |
| 2026-12-08 | cmdline rdinit=/lynx/init (initramfs NOT actually in Image: still build #50) | panic | reason "VFS: Unable to mount root fs on unknown-block(0,0)" | full log | rdinit target missing -> kernel falls back to root=/dev/ram0 (from ABL cmdline) -> panic. Built-in initramfs was not included; check INITRAMFS_SOURCE / rebuild |
| 2026-12-08 | built-in initramfs (busybox) + rdinit=/lynx/init, build #51 | /lynx/init runs at 0.578 s, sysrq-c panic -> DSS WDT | reason sysrq triggered crash | LYNX: lines in LAST KMSG | MILESTONE: own userspace on mainline. 8 CPUs (A55 d05 x4, A78 d41 x2, X1 d44 x2), MemTotal 7.3 GiB. Only arch_timer/pmu/pdma/vgic IRQs; no UFS, no UDC, no UART: stock DT compatibles don't match mainline drivers -> Phase 2 (own DT) is next |
| 2026-12-08 | (design) DEV built-in DTB override: dev-lynx-dtb.S .incbin + __fdt_pointer swap in setup_arch before setup_machine_fdt | | | | pi/early_map_kernel still reads ABL's DT (kaslr-seed, overrides); boot.img cmdline/initrd ignored, bootargs from our DTS |
| 2026-12-08 | DEV built-in DTB override (dev-lynx-dtb.S), own gs201-lynx.dts (memory + 28 carve-outs, no MCT) | /lynx/init at 0.206 s, sysrq panic | 0xbaba / mode 0x4f | LYNX: lines | MILESTONE (Phase 2a): mainline boots with OUR DT. "Machine model: Google Pixel 7a", cmdline from our bootargs, 7.6 GB available. Bound: ramoops, psci, simple-pm-bus, serial8250 |
| 2026-12-09 | own DT + dwc3 (no PHY driver) + WDT kicker + /lynx/init shell on ttyGS0, kmsg on ttyGS1 | STABLE interactive shell over USB (picocom /dev/ttyACM0), full dmesg streamed | — | — | MILESTONE (Phase 3a): Pixel 7a runs mainline 7.4-rc6 with a usable USB shell, no UART, no Android needed for logs |
| 2026-12-09 | udev: ID_MM_DEVICE_IGNORE + NM_UNMANAGED for 18d1:4ee7, iface named lynx0 | USB stable, NCM up: phone 10.15.19.2 <-> host 10.15.19.1, 0% loss, ~2.5 ms | — | — | MILESTONE: network over USB. CORRECTION: the USB disconnect storms were most likely ModemManager probing the ACM ports ("AT" seen in the shell), NOT the WTCON=0 write. WDT kicker kept anyway (ramoops panic path + hang detection) || 2026-12-09 | 10 MiB host->phone over NCM (wget, http.server) | 186 Mbps | — | — | sha256 matches. Host->phone file transfer works (busybox nc quirks: needs `< /dev/null`; `-w` also times out the listen) |
| 2026-12-09 | DEV: dump PHY ctrl regs left by ABL, apply each gs101-driver difference live (T1 tune, T2 FSV off, T3 COMMONONN, T4 PIPE3 override + PMA low-power, T5 POR pulse) | link stays `configured` for every step | — | PHYT: lines | No single PHY register write breaks a running link. PMU USB PHY isolation (0x3eb0=0x3, 0x3eb4=0x1) already set by ABL |
| 2026-12-09 | mainline `phy-exynos5-usbdrd` (gs101 path) bound to gs201, DEVPHY register trace | `failed to enable ep0out`, no gadget | — | DEVPHY lines | `phy_init` called once from `dwc3_core_init`, no `phy_exit`. LINKPORT.HOST_NUM_U3=1 -> `exynos5_usbdrd_usb_v3p1_pipe_override()` runs before dwc3 core init |
| 2026-12-09 | same, PIPE3 override skipped (DEV patch) | gadget enumerates, shell + NCM | — | — | **MILESTONE: USB gadget with the mainline PHY driver on gs201.** Culprit: PIPE3 force + PMA low-power at init while only the UTMI PHY is used. Tune/FSV/COMMONONN/POR are fine. Upstream fix TBD (gs201 compatible + flag, or bring up the USBDP PHY) |
| 2026-12-09 | host udev RUN rule (`tools/host/70-lynx.rules`) assigns 10.15.19.1/24 to lynx0; phone init keeps 10.15.19.2 on usb0 | ping works with no manual `ip addr` | — | — | Auto-IP works on both sides |
| 2026-12-09 | cable unplug + replug | no re-enumeration; link monitor panics after the timeout | 0xbaba sysrq | LYNX: udc lines | KNOWN LIMITATION (fixed later the same day by the TCPC + PHY orientation switch, see below). VBUS is forced valid in UTMI (0x30), so the controller sees an unplug as bus suspend (DSTS.USBLNKST=3, L2) and never notices the replug. Toggling soft_connect every 10 s for 10 min did not help (PHY stays in L2). Needs real VBUS/role from the TCPC (MAX77759, Phase 3). Do not unplug the cable |
| 2026-12-09 | soak, cable left in: ping 1/s + NCM | ~32 min, 0 disconnects (last enumeration 04:36:24), 0 ping errors | — | — | USB gadget with the mainline PHY driver is stable as long as the cable stays plugged in |
| 2026-12-09 | DEV: read CMU_TOP PLL CON3 by hand (rd32) | SHARED0 347/4/0, SHARED1 227/3/0 (STABLE=0 but MUX_SEL=1, constant), SHARED2 130/4/0, SHARED3 108/4/0, LF_MIF 274/4/1, SPARE off | — | — | Base 0x1e080000, gs201 CON3 offsets, pll0822x field layout confirmed. ABL uses different M/P than the CAL-IF tables for SHARED1-3 (recalc reads registers, no set_rate on shared PLLs) |
| 2026-12-09 | GPA1_DAT (0x180d0024) bit 6 | 0 | — | — | **OSCCLK is 24.576 MHz, not 26 MHz** (CAL-IF picks FIN from this bit). DT fixed: ext_24_5m |
| 2026-12-09 | clk-gs201.c CMU_TOP, read-only (no clk_regs, no auto gating, CLK_OF_DECLARE) | boots, USB fine; all TOP PLL rates equal the hand-decoded values, no orphans, only SPARE = 0; USI/UFS/USB branch rates sane (PERIC IP 399.36 MHz, UFS 177.66 MHz) | — | clk_summary | 41 min without disconnect |
| 2026-12-09 | CMU_PERIC1 read-only (0x10c00000) | no orphans; USI13 ipclk 399.36 MHz, pclk 66.56 MHz = hand-read registers | — | clk_summary | ABL already set CONTROLLER_OPTION 0xf1000000 (= mainline global auto gating) |
| 2026-12-09 | USI13 + HSI2C13 (sysreg_peric1 0x10c20000 +0x1014, SPI 695), no pinctrl | /dev/i2c-0; TCPC @0x25 VENDOR_ID 0x0b6a, PRODUCT_ID 0x7759, POWER_STATUS 0x0d | — | i2crd | **First real consumer of our clocks** (gates toggled by CCF). USI mode reg 0x4 (I2C) and USI_OPTION 0x1 unchanged |
| 2026-12-09 | GPIO_ALIVE pinctrl (0x180d0000) with the gs101 bank table, gs201 EINT SPIs | all banks registered, registers left as ABL set | — | — | Layout verified by register reads; gpa9-7 (TCPC IRQ) = SPI 41; downstream has no ALIVE_EINT19 (gpa2-4 without IRQ) |
| 2026-12-09 | MAX77759 TCPCI (tcpci_maxim), sink/device only, PD off, no vbus-supply | port0 [sink] [device], partner attached, gpa9-7 IRQs counting | — | — | 'Failed to get vbus regulator handle' is expected for sink-only (driver returns success) |
| 2026-12-09 | + connector port@0 -> PHY orientation-switch, dwc3 still peripheral | first try: dwc3 defers forever ('failed to get extcon'); OTG + usb-role-switch: 'IRQ index 0 not found'; peripheral + bare 'usb-role-switch' property: works | — | ramoops | dwc3_get_extcon() follows the PHY graph port to the connector unless 'usb-role-switch' is present. Role switch (1g-b) TODO |
| 2026-12-09 | cable unplug + replug with the orientation switch | **5/5 re-enumerate** (4-11 s unplugged); one transient 'can't set config, -110' that self-recovered | — | LYNX: udc lines | **Replug fixed.** UTMI 0x30 (attached) <-> 0x00 (detached) driven by the TCPC. Flipped plug untested: this cable/port does not enumerate flipped even on Android |
| 2026-12-09 | soak with CMU TOP/PERIC1 + I2C + ALIVE pinctrl + TCPC kernel, cable left in: ping 1/s | ~15 min, 914/914 replies, 0 disconnects | — | — | Stable (15 min soak is the standard) |
| 2026-12-09 | CMU_HSI0 read-only, then USB PHY/glue/dwc3 on real HSI0 gates; dummy USB clocks removed | USB works, replug works; dwc3 GUCTL.REFCLKPER 25 -> 52 ns (real ref clock is 19.2 MHz, the old dummy said 40) | — | clk_summary | HSI0 CONTROLLER_OPTION 0xf1000000 (auto gating by ABL), so CCF gating the PHY clocks is safe |
| 2026-12-09 | CMU_HSI2 read-only | UFS UNIPRO 177.66 MHz, ACLK/FMP 266.5 MHz | — | clk_summary | |
| 2026-12-09 | UFS with google,gs101-ufs | link up, NOP OUT responses all zero, probe fails | — | dmesg | gs201 HCI takes UTRD response/PRDT offsets in DWORDs: new google,gs201-ufs without UFSHCD_QUIRK_PRDT_BYTE_GRAN (dma-coherent was not the cause) |
| 2026-12-09 | + gs201 drvdata | NOP OUT ok; HS-G4 and HS-G1: 'failed to get cdr lock', DL error 0x80000002, first SCSI command times out, init blocked | — | ramoops | |
| 2026-12-09 | DEV probe gate ufs_exynos.dev_probe + sysfs bind | bind: 'No such device'; DT 'compatible' read as garbage | — | /proc/device-tree | **BUG in our DEV embedded DTB:** dev-lynx-dtb.S was in .init.rodata, freed after boot while the unflattened DT points into it. Moved to .rodata |
| 2026-12-09 | PHY PMA COMN 0xA4: ABL 0x22, after our PHY init 0x11 | — | — | rd32 | gs201 CAL-IF uses a 38.4 MHz UFS refclk: PMA COMN 0xA4 = 0x22 and PCS attr 0x202 = 0x2. Added as google,gs201-ufs-phy (gs101 tables + 0xA4) and gs201 pre_link |
| 2026-12-09 | UFS with the refclk fix | **UFS WORKS: HS-G4 x2, CDR locked, 4 LUNs, sda 127.98 GB, GPT parsed (59 sd* entries), 860 MB/s sequential read** | — | — | dma-coherent + IOCC (0x13) verified: identical md5 of 3 regions after drop_caches |
| 2026-12-09 | UFS probing at boot (no manual bind) | 59 partitions at 0.3 s, shell normal | — | — | Escape hatch kept: ufs_exynos.dev_probe=0. Nothing mounted, nothing written to UFS |
| 2026-12-09 | NFS root over NCM (/lynx/init chroots the shells into lynx.nfsroot=10.15.19.1:/srv/lynx), Alpine 3.25 aarch64, host NAT via wlo1 | mounted in 0-2 s, hostname/route/DNS/time set by init (time from the NFS server mtime, no RTC yet), apk works over TLS | — | — | **MILESTONE: full Linux userspace on mainline, nothing written to UFS.** i2c-tools: TCPC 0x25 = 0x0b6a/0x7759; i2cdetect on bus 0 also sees 0x36 |
