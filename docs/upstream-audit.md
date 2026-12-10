# Upstream audit of DEV changes (Dec 2026)

Goal: everything that stays in the port must be acceptable on LKML. Each DEV
item is either (A) dropped before upstream, (B) reworked into a proper
driver/binding change, or (C) already upstream-shaped.

Sources: `dev/patches/0001-dev-boot-instrumentation.patch` (changes to
`~/src/linux`), `kernel/` overlay (clk-gs201.c, dt-bindings), `dts/`.

## A. Debug only: drop (keep in a separate never-upstream debug patch)

| Item | Where |
|---|---|
| `dev_progress()` SMC writes to PMU SYSIP_DAT0 | arm64 head.S, pi/map_kernel.c, setup.c, init/main.c, kernel/panic.c, asm/dev_progress.h |
| forced cl0 WDT reset on invalid DT | setup.c |
| `DEVPHY` register dumps | phy-exynos5-usbdrd.c |
| DSS panic notifier, framebuffer probe | soc/samsung/gs201-dss-dev.c, gs201-fbprobe.c |
| UFS `dev_probe` module param | ufs-exynos.c |
| `LYNX:` logs, PMIC register dumps, IBIM/INTxM dumps | sec-acpm.c |
| ramoops node, nfsroot/rdinit bootargs, `reg_usb_dummy` | gs201-lynx.dts |
| initramfs tools (rd32, i2crd, rebootto), /lynx/init | repo only, never in the kernel |

## B. Workarounds that must become real code

| # | DEV item | Upstream form | Size |
|---|---|---|---|
| B1 | Built-in DTB (`dev-lynx-dtb.S`, `__fdt_pointer` swap in setup_arch) | Boot our DTB through the normal path: ABL takes the DTB from the boot image / vendor_boot (+ DTBO). Find the flow Pixel 6 mainline uses and drop the override | research + scripts |
| B2 | APC watchdogs kicked in head.S and from /lynx/init (rd32) | `s3c2410_wdt` support for gs201 cl0/cl1 (gs101 compatibles exist), DT nodes, PMU syscon bits | M |
| B3 | Exynos MCT `TIMER_OF_DECLARE` commented out | Find why MCT breaks on gs201 (it works on gs101) and fix, or describe MCT correctly / leave it out of the DT without touching the driver | S-M |
| B4 | USB PHY: skip `pipe_override` | gs201 PHY variant (`google,gs201-usb31drd-phy`) with the right init sequence, documented reason | S |
| B5 | UFS: gs201 drv data, 38.4 MHz refclk PCS/PMA values, gear limits | Clean `google,gs201-ufs` + `google,gs201-ufs-phy` patches with bindings; gear-limit parsing as its own patch | M (mostly done) |
| B6 | S2MPG12 probe-only path in sec-acpm.c (CHIPID/RTC/IRQ/pwrkey) | Real S2MPG12 support in sec-core: device type, regmaps (COMMON/PMIC/RTC/METER), irq chip (5 INT regs), cells (rtc via `s2mpg10-rtc`-compatible cell, regulators, pwrkey). Bindings `samsung,s2mpg12-pmic` | L |
| B7 | VGPIO2AP ioremap + IPEND ack inside sec-acpm.c | New irqchip driver for SYSREG_VGPIO2AP INTC0 (chained from SPI 72), PMIC uses it as interrupt parent. Binding | M |
| B8 | ACPM TMU: read-only thermal zones in exynos-acpm.c | gs201 data for mainline `acpm-tmu.c` (sensor groups, INTPEND regs), sensor via the TMU node, not acpm_ipc | M |
| B9 | ACPM clocks reuse `"gs101-acpm-clk"` | gs201 entry in clk-acpm (own name/table) | S |
| B10 | ALIVE pinctrl as `google,gs101-pinctrl` + alias pinctrl0 | `google,gs201-pinctrl` bank tables (all pinctrl blocks, correct EINT layout, gpa2-4 without EINT) in pinctrl-exynos-arm64.c + binding | M |
| B11 | clk-gs201.c read-only (no clk_regs, no auto clock gating) | Full CMU drivers like gs101 (TOP, APM, HSI0, HSI2, PERIC0/1, MISC...), CLK_OF_DECLARE for TOP only, gate ops, `auto_clock_gate` | L |
| B12 | `ufs-exynos` / acpm gs201 compatibles have no bindings | YAML binding updates for every new compatible (acpm-ipc, mbox, ufs, ufs-phy, usb phy, pinctrl, cmu, s2mpg12, vgpio irqchip, tmu) | M |
| B13 | DT: thermal zones use `#thermal-sensor-cells` on acpm_ipc | Follows B8 (TMU node as sensor) | S |

## C. Already upstream-shaped (keep)

- gs201 `exynos-acpm` compatible + optional clk child (needs binding, B12).
- Fuel gauge `maxim,max77759-fg` (max17042), MAX77759 MFD/charger/nvmem,
  `nvmem-reboot-mode`: same as gs101-pixel-common.dtsi.
- TCPC `maxim,max77759-tcpci`, connector graph, dwc3 role switch.
- cpufreq-dt OPP tables + cooling maps (as gs101.dtsi).
- `build-kernel.sh` config fragment handling (repo only).

## Status

| Item | State |
|---|---|
| B9 ACPM clocks | done (#125): `gs201-acpm-clk` entry, `google,gs201-acpm.h`, acpm-ipc + mbox bindings, clk child registration back to mainline code |
| B4 USB PHY | done (#126): `google,gs201-usb31drd-phy` with `keep_pma_on` (pipe override kept, PMA not put in low power, as the vendor driver does for SS-capable PHYs); DEVPHY dumps removed; replug OK |
| B5 UFS | done (#128): `google,gs201-ufs` / `google,gs201-ufs-phy` without gs101 fallback (not compatible), `dev_probe` param and the unused gear-limit parsing dropped, comments rewritten, bindings updated; HS-G4 x2 rate B, sda read 1.4 GB/s. The gs201 PHY table still duplicates the gs101 one plus one PMA write: ask reviewers whether to factor it |
| B10 pinctrl | done (#129): `google,gs201-pinctrl` / `google,gs201-wakeup-eint`, full gs201 bank tables from downstream pinctrl-gs201.c (9 controllers, gs101 order + HSI2UFS for gph3; ALIVE gpa2 has 4 pins, FLTCON offsets differ from gs101 from gpa3 on, gpp19 has 5 pins); bindings updated; eint-gpa2-4 warning gone; TCPC and MAX77759 IRQs on gpa9 still fire |
| B3 MCT | done (#127): exynos_mct.c back to mainline. Our DT has no MCT node (it only broke the stock-DT boot); arch timer at 24.576 MHz. Describing MCT needs CMU_MISC first |
| B2 watchdog | done (#130): CMU_MISC added read-only (`google,gs201-cmu-misc`, 0x10010000, CAL-IF tables) for the WDT pclk gates; `watchdog@10060000/10070000` as `"google,gs201-wdt", "google,gs101-wdt"` (PMU offsets/bits identical to gs101, no driver change), SPI 797/798, cluster-index 0/1; samsung-wdt.yaml gains the gs201+gs101 pair. head.S WTCNT reload and the /lynx/init rd32 kicker removed; init runs busybox `watchdog -T 60 -t 10` on both. Starving them resets the phone at 59 s; 15 min soak (5 min 8-thread load) OK. gs201 clock binding (cmu-misc etc.) still to write (B12) |

## Proposed order

1. U1: split the patch: `debug/` (A) vs feature patches, one topic each.
2. U2: B1 boot flow (removes the biggest non-upstream hack, and the DTS
   then has to be valid for ABL+DTBO).
3. U3: small ones: B9, B4, B5 + B12 for them.
4. U4: B10 pinctrl, B2 watchdog, B3 MCT.
5. U5: B6/B7 S2MPG12 + VGPIO2AP irqchip, then B8 TMU.
6. U6: B11 full CMU drivers.

Each step keeps the phone booting to the NFS shell with USB, UFS, battery,
thermal and cpufreq as now.
