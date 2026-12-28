# Pixel 7a (lynx) hardware notes

Source of truth: downstream DT in `kernel/devices/google/gs201`, branch `android-gs-lynx-6.1-android16`
(commit 606d4345bc0d, 2025-06-07), `dts/`. Board (lynx) DT: `kernel/devices/google/lynx`.
Every row marked TODO must be filled from downstream sources, never from memory.

## SoC
| Item | Value | Source / status |
|------|-------|-----------------|
| SoC | Google Tensor G2, gs201 (Samsung Exynos9855), Product ID 0x09855, **rev B0** (confirmed via ABL log) | `docs/logs/abl-dmesg-2026-12-07.txt` |
| Downstream SoC DT | `gs201.dtsi`, `gs201-b0.dts` (production silicon rev B0, verify) | gs201/dts |
| CPUs | 8 cores, `cpu@0`..`cpu@700` (one Aff1 per core). Downstream compatible is generic `arm,armv8`; by capacity-dmips-mhz: cpu0-3 = 250 (A55), cpu4-5 = 927 (A78), cpu6-7 = 1024 (X1). PSCI 1.0 | `gs201-cpu.dtsi` |
| GIC | `arm,gic-v3`, GICD @ `0x10400000` (0x10000), GICR @ `0x10440000` (0x100000, 8 CPUs), maintenance PPI 9 | `gs201.dtsi` |
| Timer | `arm,armv8-timer`, PPI 13/14/11/(10, verify) | `gs201.dtsi` |
| Debug UART | `0x10A00000` (same as gs101), `earlycon=exynos4210,mmio32,0x10A00000 console=ttySAC0,115200n8` | `gs201.dtsi` chosen/bootargs |
| Other UARTs | `serial_1..5` @ `0x10900000` + n*`0x10000`, `samsung,exynos-uart`, separate uart clk, USI/PERIC0 | `gs201-usi.dtsi` |
| Pinctrl banks | `pinctrl_0` 180D0000, `_1` 180E0000, `_2` 17A80000, `_3` 17940000, `_4` 10840000, `_5` 10C40000, `_6` 11840000, `_7` 14440000, `_8` 14460000 | `gs201.dtsi`, `gs201-pinctrl.dtsi` |
| CMUs | 38 blocks, not in DT (CAL-IF). Base addresses from `cal-if/gs201/cmucal-sfr.c`; see "Clock controllers" below | `cmucal-sfr.c` |
| UFS | `ufs@14700000`, `samsung,exynos-ufs`; device SK hynix HN8T05DEHKX073, UFS 3.1, 128 GB, HS gear 4 | `gs201-ufs.dtsi`, ABL log |
| PCIe | `pcie_0@11920000` (modem, by elimination - verify), `pcie_1@14520000` (Wi-Fi, Gen2, MSI); both 2 lanes, `samsung,exynos-pcie-rc` + sysmmu | `gs201-pcie.dtsi`, `gs201-lynx-wlan.dtsi` |
| GPU | `mali@28000000`, downstream `arm,malit6xx` (kbase); upstream target Panthor `arm,mali-valhall-csf` | `gs201-gpu.dtsi` |
| Display | Exynos DPU/DECON | `gs201-drm-dpu.dtsi` |
| PMIC | **S2MPG12 + S2MPG13** (confirmed via ABL log; gs101 uses S2MPG10/11) via ACPM, MFD buses i2c20/i2c21 | ABL log, `gs201-pmic.dtsi` |
| AoC | present | `gs201-aoc.dtsi` |

## Board (lynx)
Board DT: `kernel/devices/google/lynx`, branch `android-gs-lynx-6.1-android16` (commit 2347bbf27aba), `dts/`.
Production board: `gs201-lynx-mp1_0.dts` (proto/evt/dvt/pvt are pre-production).

| Item | Value | Source / status |
|------|-------|-----------------|
| Touch | Goodix `goodix,nottingham` on SPI `spi_0`, IRQ TS_INT_L = GPA7[0] (dev1_0 boards: Focaltech `focaltech,ts`) | `gs201-lynx-touch.dtsi`, `gs201-common-touch.dtsi` |
| Wi-Fi / BT | Qualcomm QCA6490 (`qcom,cnss-qca6490`) on `pcie_1`; upstream candidate: ath11k (verify) | `gs201-lynx-wlan.dtsi`, `gs201-lynx-bluetooth.dtsi` |
| Modem | Exynos S5300 | `gs201-cp-s5300-sit.dtsi` |
| Panel | **Samsung S6E3FC5** on this unit (`samsung-s6e3fc5:sdc-s6e3fc5`), DSI0 4 lanes, command mode, DSC, 1080x2400; DT also lists s6e3fc3-l10/p10 for other units | ABL log, `gs201-lynx-display.dtsi` |
| Wired charging / TCPC | **MAX77759** TCPC (same IC as gs101); `google,charger` | ABL log |
| Fuel gauge | Maxim gauge "MG5", device name 0x6200 (identify exact part) | ABL log |
| Haptics | Cirrus CS40L26 | ABL log |
| NFC | ST21NFC | ABL log |
| Modem FW | g5300q (Exynos S5300) | ABL log |

## Upstream porting notes
- Clocks are the largest Phase 1 item: upstream `clk-gs101.c` style needs per-CMU tables that downstream keeps in CAL-IF code, not DT.
- GPU node must be rewritten for Panthor; kbase-only helper nodes (memory group manager, priority control, protected allocator) are dropped.

## Downstream driver sources (reference for mainline porting)
`repo sync` of `android-gs-lynx-6.1-android16` includes `private/google-modules/` (~303 MB, GPL):
amplifiers, aoc, aoc_ipc, bluetooth, bms, display, edgetpu, fingerprint, gps, gpu, gxp, hdcp,
lwis, misc, nfc, perf, power, radio, sensors, soc, touch, trusty, typec, uwb, video, wlan.

`soc/gs/drivers/`: block, bts, char, clk, clocksource, cpufreq, devfreq, dma, dma-buf, gpu, i2c,
iio, input, iommu, media, mfd, misc, pci, performance, phy, pinctrl, power, pwm, regulator, rtc,
soc, spi, spmi, thermal, tty, ufs, usb, video, watchdog.

Clocks (Phase 1): CMU data is in `soc/gs/drivers/soc/google/cal-if/gs201/` (CAL-IF), not in DT.
Code is reference only: upstream drivers are written fresh in mainline style.

## Clock controllers (CMU)
Source: `private/google-modules/soc/gs/drivers/soc/google/cal-if/gs201/`
(`cmucal-sfr.c` 17434 lines: registers; `cmucal-node.c` 3594: PLL/mux/div/gate;
`cmucal-vclk.c` 6320: virtual clocks; `cmucal-qch.c` 1301: Q-channels). Each block is 0x8000.

| CMU | Base | Phase | | CMU | Base | Phase |
|-----|------|-------|-|-----|------|-------|
| TOP | 0x1e080000 | 1 | | AUR | 0x25a00000 | - |
| MISC | 0x10010000 | 1 | | CPUCL0 | 0x20c00000 | 3 |
| PERIC0 | 0x10800000 | 1 | | CPUCL1 | 0x20c10000 | 3 |
| APM | 0x18000000 | 1 | | CPUCL2 | 0x20c20000 | 3 |
| HSI0 | 0x11000000 | 2 | | G3D | 0x27f00000 | 5 |
| HSI2 | 0x14400000 | 2 | | MIF | 0x20800000 | 3 |
| PERIC1 | 0x10c00000 | 2 | | DPU | 0x1c000000 | 4 |
| HSI1 | 0x11800000 | 6 | | DISP | 0x1c200000 | 4 |
| AOC | 0x1a000000 | 7 | | NOCL0 | 0x1e000000 | - |
| NOCL1A | 0x20000000 | - | | NOCL1B | 0x1e800000 | - |
| NOCL2A | 0x1f000000 | - | | S2D | 0x18830000 | - |
| TPU | 0x1cc00000 | - | | EH | 0x17000000 | - |
| GSACORE | 0x17a00000 | - | | GSACTRL | 0x17900000 | - |
| BO | 0x1ca00000 | - | | CSIS | 0x1a400000 | 9 |
| DNS | 0x1b000000 | 9 | | G2D | 0x1c600000 | - |
| G3AA | 0x1a800000 | 9 | | GDC | 0x1d000000 | 9 |
| IPP | 0x1ac00000 | 9 | | ITP | 0x1b400000 | 9 |
| MCSC | 0x1b700000 | 9 | | MFC | 0x1c800000 | - |
| PDP | 0x1aa00000 | 9 | | TNR | 0x1bc00000 | 9 |

Many bases appear to match gs101 (TOP, MISC, PERIC0/1, HSI0, HSI2); APM differs.
Verify against mainline `gs101.dtsi` before reusing anything.
Plan: generate upstream-style clock tables from CAL-IF with a script rather than by hand.

## Stock boot chain (factory CP4A.261205.008.B2)
- boot.img: header v4, kernel only, LZ4 legacy (~16 MB), no ramdisk, no DTB.
- init_boot.img: generic ramdisk. vendor_boot.img: vendor ramdisk + cmdline + bootconfig, no DTB.
- vendor_kernel_boot.img: header v4, vendor (module) ramdisk + DTB = 3 concatenated SoC DTBs,
  root `soc_id` 0x09855000, 0x09855001 and none. On this unit (ABL reports "Soc rev: B0") ABL
  used the one without `soc_id`: found 2026-12-28 by diffing the DT it passed to Linux.
  Board DT is applied by ABL as an overlay from `dtbo`.
- Stock cmdline: `earlycon=exynos4210,0x10A00000 console=ttySAC0,115200 ...`

### 2026-12-08: unexplained hard reset on stock Android
Stock Android rebooted ~83 s after boot, power key not pressed by the user.
PMIC/ABL signature: S2MPG12 PWRONSRC 0x4, OFFSRC1 0x10, OFFSRC2 0x0, S2MPG13 OFFSRC1 0x11,
RST_STAT 0xc0000 PIN_RESET|PO_RESET, reason 0xcccc longkey,master_dc.
Reference: a deliberate 10-15 s power-key hold gives the IDENTICAL signature.
=> PMIC saw a real long press on the power-key line (suspect intermittent key/flex
or mechanical pressure). Stock kernel was running: unrelated to mainline work.
PO_RESET wipes ramoops (LNXDBG magic bit-decayed); take the bugreport on first Android boot.
Bit meanings of PWRONSRC/OFFSRC are not defined in downstream or mainline headers.

### Stock memory map (Android /proc/iomem, root)
80000000-901fffff System RAM (GKI: code 80010000-81bfffff, data 82020000-822bffff,
reserved 81c00000-8201ffff, 87fff000-87ffffff, 90000000-90039fff)
90200000-905fffff reserved (gsa@90200000); 90600000-91dfffff RAM;
91e00000-973fffff reserved (tpu_ctx, tpu_fw@93000000, aoc@94000000, xhci_dma@97000000);
97400000-97ffffff RAM; 98000000-984fffff reserved (gxp_fw, gxp_scratchpad); 98500000-b4ffffff RAM.
High reserved: abl@f8800000, dss_log@fd3f0000, debug_kinfo@fd3fe000, ramoops@fd3ff000,
bldr_log@fd800000, suspend_diag_log@fd90c000.
ABL loads the kernel Image at PA 0x80000000. Stock GKI image_size 0x22c0000 (_end 0x822c0000).
Correction: arch timer / system counter on gs201 runs at 24.576 MHz (same as gs101).