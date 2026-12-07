# Pixel 7a (lynx) hardware notes

Source of truth: downstream DT in `kernel/devices/google/gs201`, branch `android-gs-lynx-6.1-android16`
(commit 606d4345bc0d, 2025-06-07), `dts/`. Board (lynx) DT: `kernel/devices/google/lynx`.
Every row marked TODO must be filled from downstream sources, never from memory.

## SoC
| Item | Value | Source / status |
|------|-------|-----------------|
| SoC | Google Tensor G2, gs201 (Samsung Exynos9855) | upstream gs101 discussion on LKML |
| Downstream SoC DT | `gs201.dtsi`, `gs201-b0.dts` (production silicon rev B0, verify) | gs201/dts |
| CPUs | 8 cores, `cpu@0`..`cpu@700` (one Aff1 per core). Downstream compatible is generic `arm,armv8`; by capacity-dmips-mhz: cpu0-3 = 250 (A55), cpu4-5 = 927 (A78), cpu6-7 = 1024 (X1). PSCI 1.0 | `gs201-cpu.dtsi` |
| GIC | `arm,gic-v3`, GICD @ `0x10400000` (0x10000), GICR @ `0x10440000` (0x100000, 8 CPUs), maintenance PPI 9 | `gs201.dtsi` |
| Timer | `arm,armv8-timer`, PPI 13/14/11/(10, verify) | `gs201.dtsi` |
| Debug UART | TODO: `serial_0` (gs101 console: `0x10A00000`) | `gs201-usi.dtsi` |
| Other UARTs | `serial_1..5` @ `0x10900000` + n*`0x10000`, `samsung,exynos-uart`, separate uart clk, USI/PERIC0 | `gs201-usi.dtsi` |
| Pinctrl banks | `pinctrl_0` 180D0000, `_1` 180E0000, `_2` 17A80000, `_3` 17940000, `_4` 10840000, `_5` 10C40000, `_6` 11840000, `_7` 14440000, `_8` 14460000 | `gs201.dtsi`, `gs201-pinctrl.dtsi` |
| CMUs | Not in DT: downstream uses CAL-IF with a single `clock-controller@1e080000`. Per-CMU addresses/registers must come from downstream `cal-if/gs201` driver source | `gs201.dtsi` |
| UFS | `ufs@14700000`, `samsung,exynos-ufs`; sysreg `google,gs201-sysreg-hsi2` | `gs201-ufs.dtsi` |
| PCIe | `pcie_0@11920000`, `pcie_1@14520000`, both 2 lanes, `samsung,exynos-pcie-rc` + sysmmu; which carries Wi-Fi vs modem TODO | `gs201-pcie.dtsi` |
| GPU | `mali@28000000`, downstream `arm,malit6xx` (kbase); upstream target Panthor `arm,mali-valhall-csf` | `gs201-gpu.dtsi` |
| Display | Exynos DPU/DECON | `gs201-drm-dpu.dtsi` |
| PMIC | TODO (gs101: S2MPG10/11 via ACPM); ACPM MFD buses aliased i2c20/i2c21 | `gs201-pmic.dtsi`, `gs201.dtsi` aliases |
| AoC | present | `gs201-aoc.dtsi` |

## Board (lynx)
| Item | Value | Source / status |
|------|-------|-----------------|
| Touch | SPI on `spi_0`, `touchscreen@0`, IRQ TS_INT_L = GPA7[0]; controller compatible in board DT (TODO) | `gs201-common-touch.dtsi` |
| Modem | Exynos S5300 | `gs201-cp-s5300-sit.dtsi` |
| Wi-Fi / BT | TODO chip (Broadcom, verify) | board DT |
| Panel | TODO | board DT |
| Charger / TCPC | TODO (gs101: MAX77759) | `gs201-common-typec.dtsi`, board DT |
| Fuel gauge | TODO | board DT |

## Upstream porting notes
- Clocks are the largest Phase 1 item: upstream `clk-gs101.c` style needs per-CMU tables that downstream keeps in CAL-IF code, not DT.
- GPU node must be rewritten for Panthor; kbase-only helper nodes (memory group manager, priority control, protected allocator) are dropped.