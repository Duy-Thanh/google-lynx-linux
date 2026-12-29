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

### ramoops readback test (2026-12-07, Stock ROM CP4A.261205.008.B2)
`adb bugreport` -> "LAST KMSG (/sys/fs/pstore/console-ramoops-0)" is readable without root.
After a clean `adb reboot` it held only "No kernel logs" + the ABL log, and ABL reported
`[PSTORE] unable to get a real pram. create a dummy pram buffer`: ABL manages the region
and only keeps a previous kernel log if it finds a valid "pram". Conditions unknown;
to be checked on the first mainline panic (panic=5) and in downstream sources.

ABL decides using the downstream debug-snapshot (DSS) header: the kernel writes the reset
reason there (0xCAFE normal reboot, 0xBABA panic, 0xCACB emergency). ABL printed
"Reboot reason: 0xcafe", i.e. normal reboot -> previous kernel log dropped ("dummy pram").
Mainline has no DSS driver, so the reason stays stale; ramoops may be wiped after a mainline
panic. If confirmed, add a dev-only panic hook writing 0xBABA to the DSS header
(not for upstream). Source: private/google-modules/soc/gs/drivers/soc/google/debug/.

DSS header layout (downstream `include/dt-bindings/soc/google/debug-snapshot-def.h`):
EMERGENCY_REASON at header+0x300 (0xBABA panic, 0xCAFE normal reboot), SCRATCH at +0x100,
PANIC_STRING at +0xC00. Header physical address: TODO (downstream reserved-memory).
First mainline boot confirmed: ABL wiped ramoops ("No kernel logs") with stale 0xCAFE.

### klog partition (found 2026-12-08)
/dev/block/by-name/klog (sda2, 16 MiB) holds bootloader logs incl. post-WDT DSS dump
(RST_STAT, S2D status, core reg table). Restricted from `fastboot fetch`; readable with
root: `su -c dd if=/dev/block/by-name/klog of=/sdcard/klog.img bs=1M`.
After an "APM Watchdog" reset it also has the last lines of the ACPM firmware log (newest
first, 49.152 MHz ticks). Under Linux: dd of /dev/sda2, then `strings`. A dump can hold serial
numbers: do not commit it.
Some lines bit-flipped (RAM decay copied to flash). S2D full dump blocked: "No PD user consent".
dpm_a/dpm_b (36 KiB): debug policy (ABL: "[DPM] check header failed").

Host setup (Gentoo): ModemManager probes new ACM ports (sends "AT"), which caused the gadget
to disconnect repeatedly. Install /etc/udev/rules.d/70-lynx.rules (ID_MM_DEVICE_IGNORE for
18d1:4ee7, NM_UNMANAGED, name the NCM iface lynx0), then:
  sudo ip addr add 10.15.19.1/24 dev lynx0 && sudo ip link set lynx0 up

## Debug strategy by failure point
| Kernel dies | Tool |
|-------------|------|
| before framebuffer | `fastboot oem dmesg` (reset reason) + ramoops |
| after simplefb, before USB | fbcon on panel |
| after USB is up | `ttyGS0` / SSH over NCM |
| anywhere (needs hardware) | UART over SBU |
| after pstore init (~1 s), kernel reboots | ramoops -> boot Android -> `adb bugreport`, LAST KMSG (unverified, see DSS note) |

## Log
| Date | ABL version | Result |
|------|-------------|--------|
| 2026-12-07 | lynx-17.0-16466937 | `oem help` invalid. `oem uart enable` / `oem uart config 3000000`: "oem command (uart) is not allowed when locked" -> command exists, requires unlocked bootloader |
| 2026-12-07 | lynx-17.0-16466937 | After `fastboot flashing unlock`: `oem uart enable` OKAY, `oem uart config 3000000` OKAY |