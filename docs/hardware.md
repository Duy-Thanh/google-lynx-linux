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
| CMUs | Not in DT: downstream uses CAL-IF with a single `clock-controller@1e080000`. Per-CMU addresses/registers must come from downstream `cal-if/gs201` driver source | `gs201.dtsi` |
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