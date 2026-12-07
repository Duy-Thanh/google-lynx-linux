# UART console on Pixel 7a (lynx)

Pixel 6 and later route a debug UART to the USB-C SBU1/SBU2 pins. It is
enabled from the bootloader and needs a debug-accessory adapter.

## Hardware
- **USB-Cereal** (open hardware by Google, github.com/google/usb-cereal):
  presents the CC termination for debug accessory mode and breaks SBU out
  to UART. Recommended over a hand-made cable.
- **USB-UART adapter** that supports the SBU voltage level. Check the
  USB-Cereal docs/schematic for the level and TX/RX mapping before connecting.
  Never connect an unverified 3.3 V/5 V adapter directly to SBU.

## Enable UART in the bootloader
Bootloader must be unlocked. Pixel ABL has no `oem help`.

    adb reboot bootloader
    fastboot oem uart enable          # may not exist on newer ABL
    fastboot oem uart config 3000000  # documented by AOSP "Build Pixel kernels"
    fastboot reboot

Locking the bootloader does NOT disable UART, and the console can give root.
Disable UART before relocking a device for daily use.

## Host side
Pixel UART runs at 3 Mbaud (adapter must support it, e.g. FT232H/CP2102N).

    picocom -b 3000000 /dev/ttyUSB0

Exit picocom with `Ctrl-A Ctrl-X`.

## Kernel command line
From downstream gs201 DT (same UART base as gs101):

    earlycon=exynos4210,mmio32,0x10A00000 console=ttySAC0,115200n8

`scripts/build-kernel.sh` sets this by default. Check `/proc/cmdline` on a
booted kernel: ABL may append or override arguments.

## Fallback without UART
- pstore/ramoops: after a crash, reboot into a working kernel and read
  `/sys/fs/pstore/console-ramoops*`.

## Bootloader log without UART
`fastboot oem dmesg` prints the ABL/LK log (hardware probe, display init,
**Reboot Info** with RST_STAT and reboot reason). It does not contain the
Linux kernel log, but after a failed boot it shows how the previous run
ended (watchdog, panic, user reboot). Run it after every failed test boot.

## USB gadget console (normal USB-C cable)
Only available once the kernel's USB stack is up (downstream kernel: now;
mainline: from Phase 2). No earlycon. When `ttyGS0` registers, the kernel
replays the log buffer, so early messages are still visible if the kernel
survives until USB init.

    CONFIG_USB_G_SERIAL=y
    CONFIG_U_SERIAL_CONSOLE=y
    cmdline: earlycon=exynos4210,mmio32,0x10A00000 console=ttySAC0,3000000n8
    host:    picocom /dev/ttyACM0

Downstream DT bootargs say 115200n8, but ABL configures 3 Mbaud; use the
rate set with `oem uart config` and record what works in the log below.

For networking prefer CDC-NCM over RNDIS (RNDIS is being phased out).

## Debug strategy by failure point
| Kernel dies | Tool |
|-------------|------|
| before framebuffer | `fastboot oem dmesg` (reset reason) + ramoops |
| after simplefb, before USB | fbcon on panel |
| after USB is up | `ttyGS0` / SSH over NCM |
| anywhere (needs hardware) | UART over SBU |

## Log
| Date | ABL version | Result |
|------|-------------|--------|
| 2026-12-07 | lynx-17.0-16466937 | `oem help` invalid. `oem uart enable` / `oem uart config 3000000`: "oem command (uart) is not allowed when locked" -> command exists, requires unlocked bootloader |
| 2026-12-07 | lynx-17.0-16466937 | After `fastboot flashing unlock`: `oem uart enable` OKAY, `oem uart config 3000000` OKAY |