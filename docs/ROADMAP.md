# Roadmap: mainline Linux on Google Pixel 7a (lynx, Tensor G2 / gs201)

## Principles
- **Upstream-first**: no long-lived fork. This tree is a queue of patches waiting to land on LKML.
- **Reuse gs101 (Pixel 6)**: clock, pinctrl, UFS, USB, ACPM already upstream; gs201 is mostly new compatibles + data.
- **Exit criteria per phase**: don't start the next phase until the current one is met.
- **Dev device**: the daily Pixel 7a itself. Slot a (Android) stays untouched, Linux is on slot b.
- **Downstream is reference only**: `private/google-modules` and downstream DT are read for
  register/data facts; we do not build or ship Android kernels.

## Current upstream state (Dec 2026)
- gs101 + Pixel 6 DT in mainline since Linux 6.8.
- gs101 UFS working upstream; USB peripheral-only (MAX77759 TCPCI has no upstream driver).
- gs101 display: simple-framebuffer only, no real DRM driver.
- gs201: no known upstream series yet. Verify on linux-next / linux-samsung-soc before starting.

## Phases

| # | Phase | Scope | Exit criteria |
|---|-------|-------|---------------|
| 0 | Groundwork | USB-Cereal UART via USB-C SBU (`fastboot oem uart enable`), Pixel boot chain (ABL, boot/vendor_boot/init_boot, DTB/DTBO), downstream `kernel/gs` + `device/google/lynx-kernel` DTBs, build/flash automation on Gentoo host | Self-built image boots, log visible on UART |
| 1 | Minimal boot | `gs201.dtsi` + `lynx.dts`: CPUs, GIC, timer, UART (USI), CMU clocks, pinctrl; busybox initramfs | UART shell, 8 cores online, no panic; first patch series sent |
| 2 | Storage & USB | UFS + PHY, ACPM + PMIC/regulators, DWC3 + PHY gadget | Rootfs on UFS, SSH over USB |
| 3 | Power & thermal | DVFS via ACPM, thermal, power domains, charger/fuel gauge, TCPC (MAX77759) | Stable for hours, charging, no overheating |
| 4 | Display & touch | DPU/DECON DRM, DSI, panel driver, backlight, touch controller | KMS console + multitouch |
| 5 | GPU | Mali-G710 via Panthor + Mesa (PanVK/Panfrost), CSF firmware | Phosh / Plasma Mobile accelerated |
| 6 | Connectivity | PCIe controller, Wi-Fi/BT (Qualcomm WCN6740) | Wi-Fi + BT working |
| 7 | Audio & sensors (RE) | AoC (Always-on Compute) IPC protocol from downstream driver | Speaker/mic, basic sensors |
| 8 | Modem (RE) | Exynos 5300 over PCIe, Samsung IPC, ModemManager/oFono | Calls, SMS, mobile data |
| 9 | Camera | ISP driver + libcamera | Basic capture |

## Status (2026-12-29)

| # | State |
|---|-------|
| 0-1 | Done. No patch sent to LKML yet |
| 2 | Done: UFS root, boots from slot b without a PC. Shell over USB, no SSH |
| 3 | Mostly done: DVFS, thermal, charging by temperature. Open: hours of stability with charging |
| 4 | Done: DRM, 60/90 Hz, touch, display power off |
| 5 | In progress: GPU renders, scales, throttles and powers off when idle. No phone UI yet, Vulkan untested |
| 6-9 | Not started |

## To verify (do not trust until checked on device / in downstream DT)
- UART base address for gs201 (gs101 uses `0x10A00000`).
- Exact `fastboot oem uart` subcommands on current lynx bootloader.
- (Wi-Fi chip: Qualcomm WCN6740, see wifi-bt.md)

## Contacts / upstream
- Mailing lists: linux-samsung-soc, linux-arm-kernel, devicetree.
- gs101 maintainers/contributors (Linaro): Peter Griffin, André Draszik, Tudor Ambarus.
- Community: postmarketOS.