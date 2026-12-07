# Pixel 7a (lynx) hardware notes

Source of truth: downstream DT in `kernel/devices/google/gs201`, branch `android-gs-lynx-6.1-android16` (dts/).
Every row marked TODO must be filled from downstream DT, never from memory.

## SoC
| Item | Value | Source / status |
|------|-------|-----------------|
| SoC | Google Tensor G2, gs201 (Samsung Exynos9855) | upstream gs101 discussion on LKML |
| Downstream SoC DT | `gs201.dtsi`, `gs201-b0.dts` (production silicon rev B0, verify) | kernel/devices/google/gs201 |
| CPUs | TODO (expect 2x X1, 2x A78, 4x A55) | `gs201-cpu.dtsi` |
| GIC | TODO compatible / reg | `gs201.dtsi` |
| Debug UART | TODO label / reg / irq (gs101: 0x10A00000) | `gs201-usi.dtsi`, `chosen` |
| Pinctrl banks | TODO | `gs201-pinctrl.dtsi` |
| CMUs | TODO | `gs201.dtsi` |
| GPU | Mali-G710 (Valhall CSF) | `gs201-gpu.dtsi` |
| Display | Exynos DPU/DECON | `gs201-drm-dpu.dtsi` |
| UFS | TODO reg | `gs201-ufs.dtsi` |
| PCIe | TODO controllers | `gs201-pcie.dtsi` |
| PMIC | TODO (gs101: S2MPG10/11 via ACPM) | `gs201-pmic.dtsi`, `gs201-pantah-pmic.dtsi` |
| AoC | present | `gs201-aoc.dtsi` |

## Board (lynx)
| Item | Value | Source / status |
|------|-------|-----------------|
| Touch | SPI on `spi_0`, `touchscreen@0`, IRQ TS_INT_L = GPA7[0]; controller compatible set in board DT (TODO) | `gs201-common-touch.dtsi` |
| Modem | Exynos S5300 | `gs201-cp-s5300-sit.dtsi` |
| Wi-Fi / BT | TODO chip (Broadcom, verify) | board DT wlan node |
| Panel | TODO | board DT |
| Charger / TCPC | TODO (gs101: MAX77759) | `gs201-common-typec.dtsi`, board DT |
| Fuel gauge | TODO | board DT |