# Upstream audit of DEV changes (Dec 2026)

Goal: everything that stays in the port must be acceptable on LKML. Each DEV
item is either (A) dropped before upstream, (B) reworked into a proper
driver/binding change, or (C) already upstream-shaped.

Sources: `dev/patches/0001-gs201-upstream.patch` (goes to LKML) and
`0002-dev-debug.patch` (never sent), both against mainline, `kernel/` overlay (clk-gs201.c, dt-bindings), `dts/`.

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
| B8 TMU + B13 | done (#131): DEV TMU code removed from exynos-acpm.c; mainline `acpm-tmu.c` extended to one instance covering several register blocks (group `.block`, per-block regmap/IRQ, clk_bulk; gs101 unchanged as 1 block) and gains `google,gs201-tmu` (TMU_TOP 0x100a0000 SPI 801 + TMU_SUB 0x100b0000 SPI 802, PCLKs from CMU_MISC, groups indexed by ACPM zone id 0 BIG..6 AUR, masks from downstream gs_tmu_v3.c, INTPEND layout as gs101). One node because downstream sends ACPM TMU_INIT once. Zones now `thermal-sensors = <&tmu N>`, `#thermal-sensor-cells` dropped from acpm_ipc; binding google,gs101-tmu-top.yaml extended. Load: 83-88 C plateau, TOP IRQ ~5/s at the trip, 0 when idle; 15 min soak OK. Upstream question: multi-block in one node vs. two nodes sharing the TMU init |
| B7 VGPIO2AP | done (#133): new chained irqchip `drivers/irqchip/irq-gs201-vgpio2ap.c` (`google,gs201-vgpio2ap`, reg 0x182f0280+0x20, parent SPI 72, 32 level lines, two-cell). INTC0 layout found by probing: +0x288 IEN_SET (W1S, reads mask), +0x28c IEN_CLR (W1C, reads mask), +0x290 IPEND (W1C). Probe masks all lines; mask = IEN_CLR then clear IPEND, unmask = IEN_SET (since #173, see the storm below). Main PMIC = line 0. PMIC node now `interrupts-extended = <&vgpio2ap 0 IRQ_TYPE_LEVEL_HIGH>`; ioremaps of IPEND and the RX monitor removed from sec-acpm.c. gpa0-6 (gs101 uses it as EINT) is in func 2 (to APM) on gs201, so it is left alone. 3 presses = 6 IRQs, no empty ones; 15 min soak OK. Binding google,gs201-vgpio2ap.yaml added |
| B6.1 S2MPG12 type | done (#134): `include/linux/mfd/samsung/s2mpg12.h` (COMMON/PMIC register enums), `S2MPG12` device type; sec-acpm real regmaps (common 0x00-0x10, pmic 0x00-0xec, INTx precious, INTxM non-volatile, MAPLE cache without raw defaults so INTx are not read at init; RTC uses the S2MPG10 config); meter regmap made optional; probe-only path and all DEV helpers (dumps, manual RTC read, IPEND/pwrkey handler) removed; cells: `s2mpg10-rtc` only; sec-irq returns NULL for S2MPG12 until B6.2. CHIPID 0x05, IBIM1/2 0x20/0xff, PMIC regs via regmap debugfs match the old dump; rtc0 + hctosys OK; power key off until B6.4; 15 min soak OK |
| B6.2 S2MPG12 IRQ | done (#135): `enum s2mpg12_irq` + masks in samsung/irq.h (PMIC INT1..INT5 from downstream s2mpg12-irq.c: PWRON/JIG/ACOK/MRB, RTC/WTSR/SMPL, 120C/140C/TSD/SCL_SOFTRST/WLWP_ACC, OCP B1M..B10M, SMPL/WTSR timeout); `s2mpg12_irq_chip` is a single-level regmap-irq on the PMIC regmap (status INT1, mask INT1M, 5 regs): no COMMON INT_SRC level, since the APM gives the main PMIC its own vgpio2ap line. Uses the generic sec_irq_init path. INT1M..5M 0xff after probe, IRQ `s2mpg12` on vgpio2ap 0, power key presses while masked give no IRQ and no IPEND; 15 min soak OK. Meter INT (METER_INT1/2) left for the meter cell |
| B6.3 RTC alarm | done (#136): S2MPG12 cell `s2mpg10-rtc` (register-compatible RTC block) now carries the `alarm` resource S2MPG12_IRQ_RTCA0 (hwirq 10); rtc-s5m unchanged. wakealarm +10 s and 3x +5 s: each fires exactly one vgpio2ap 0 -> s2mpg12 10 -> rtc-alarm0 IRQ, wakealarm clears, IPEND clean. Soak deferred (user: soak only after a whole roadmap item) |
| B6.4 power key | done (#138): new `drivers/input/misc/s2mpg12-pwrkey.c` (CONFIG_INPUT_S2MPG12_PWRKEY), MFD cell `s2mpg12-pwrkey` with IRQ resources `pwronf` (S2MPG12_IRQ_PWRONF) and `pwronr` (PWRONR), edges swapped until #168, KEY_POWER on event0, wakeup capable. 3 presses by the user: PWRONF/PWRONR +3 each, event0 shows down/up pairs (last release fell after the 150 s capture window ended) |
| B6.5 cleanup + binding | done (#139): new binding mfd/samsung,s2mpg12-pmic.yaml (compatible, interrupts, wakeup-source, system-power-controller; regulators to be added with the regulator work); acpm-ipc binding `pmic-1` accepts samsung,s2mpg12-pmic; lynx DTS node renamed `pmic` -> `pmic-1` (the old name is deprecated), DEV comment dropped, `wakeup-source` added. No DEV/LYNX left in sec-*.c, s2mpg12-pwrkey.c, irq-gs201-vgpio2ap.c. B6 functionally complete; B6 soak still pending (user asked to hold) |
| B12 bindings | done (#141, schema-checked; booted as #143): new `clock/google,gs201-clock.yaml` (cmu-top/apm/hsi0/hsi2/misc/peric1; CMU_APM fed by the ALIVE PLL, CMU_MISC also takes oscclk unlike gs101), `arm/google.yaml` gains `google,gs201-lynx`, `google,gs201` (empty `ect` node required as on gs101). hsi2 clock-names now `ufs`/`mmc` as on gs101. `samsung,sysreg` not described yet: comes with automatic clock gating (B11). All 13 changed bindings pass dt_binding_check; no undocumented compatible left in gs201-lynx.dtb |
| U1 patch split | done (#143, boots on hardware): 0001 upstream-bound (38 files) and 0002 debug (10 files), split by file. 0001 applies to a pristine tree and its drivers + gs201-lynx.dtb build there without 0002. Lab bootargs moved to `gs201-lynx-dev.dts`, whose DTB is identical to the one embedded before. checkpatch on 0001: only "split DT bindings" / MAINTAINERS / non-const regmap_config (acpm-tmu, on purpose). Left for the real series: one patch per topic with commit messages, `DEV stage` comments in the DTS |
| B1 boot flow | done (#160, slot b): ABL loads the gs201-lynx DTB from vendor_kernel_boot + a minimal dtbo; built-in DTB, `__fdt_pointer` override and `soc_id` are gone, ABL fills memory and secure carve-outs. UART: CMU_PERIC0 (read-only), sysreg_peric0, usi_uart, serial_0 = ttySAC0. The stock vendor_boot cmdline needs `earlycon=gs101,mmio32,0x10a00000` first in bootargs (mainline-boot.md section 7). Open: gs201 compatibles for usi/uart/sysreg, uart0 pinctrl, output on the wire not checked (no cable) |
| B11 CMU drivers | in progress. CMU_MISC (#161): clk_regs, `bus` clock, automatic clock gating as on gs101 (gates become no-ops, status from +0x4000). CONTROLLER_OPTION was already 0xf1000000 from ABL, so no hardware state changed; no clock rate changed. CMU_PERIC0/1 (#162): same; TCPC I2C and UART console work. CMU_HSI0 (#163): same; USB high-speed, 100 MB over NFS at 37 MB/s before and after, 400/400 pings; replug OK on #164 (back after ~3 s, NFS survived). CMU_HSI2 (#164): same; UFS read 2 GiB at 1.3 GB/s and the hash of the first 256 MiB unchanged (read only, no write test). CMU_APM (#165): as gs101, no bus clock and option register not written; ACPM thermal/cpufreq, RTC alarm, PMIC and ALIVE GPIO IRQs work, clk_summary identical. Power key: no phantom event at boot (2 boots untouched for 40 s: 0/0), 9 user presses = +9/+9. CORRECTION (#168): the driver had the edges swapped since #138; PWRONR = key down, PWRONF = key up (downstream s2mpg12-key.c, and STATUS1.PWRON reads 1 after PWRONR). Pairs always matched in number, so counting did not show it. The press handler now re-reads STATUS1 to catch a press and release latched in one IRQ. Verified with 10 user presses (72 ms gaps, 88 ms to 1 s holds): 10/10, no early release from the STATUS1 check, ends released; the both-latched case itself was not hit by hand. CMU_TOP (#166): as gs101, no bus clock; all CMUs now use automatic gating, clk_summary identical, UFS/USB/UART/RTC/cpufreq/thermal OK. DRCG: written live on #168 (sysreg +0x104 = 0xffffffff, one block at a time), reads back PERIC0/1 0xf, MISC 0x1ffffff, HSI2 0x86370f03, HSI0 0x8007ffff, APM 0xfffff; UFS, USB, thermal, battery fine for 6+ min. The register meaning is inferred from gs101, downstream does not name it. enabled by the kernel since #169 (sysreg nodes, DTB flashed). `clk_ignore_unused` dropped (#170, "clk: Disabling unused clocks", all checks OK; it was also in build-kernel.sh CMDLINE). No PLL has a rate table, so none can be switched off. B11 functionally complete; `pd_ignore_unused` still there. CMU_TOP prints "Unable to get CMU sysreg" (no sysreg by binding, same code path on gs101) |

Open bugs found during B11:

- vgpio2ap interrupt storm: fixed in #173. IEN only gates latching into IPEND; the parent SPI follows IPEND
  itself, so it kept firing (80+ times per event, once 24618) from mask until the threaded handler was done.
  The slow handle_bad_irq printout had hidden all but one. Now mask + ack (clear IPEND), unmask only sets IEN.
  An event arriving while masked is latched on unmask (3/3). 40 RTC alarms = 40 parent interrupts, 0 empty.
  The "no empty ones" note in B7 was wrong (only child interrupts were counted).
- USB dropped and re-enumerated once by itself at 37 s on the second #169 boot (no TCPC detach event). Not seen
  again in about 6 more minutes there and two #170 boots. `lx` now picks the first /dev/ttyACM*.

DTB check leftovers (`lx check`), real gaps rather than schema noise:

- PMU: done (#175, DTB flashed to slot b 2026-12-28). `pmu_intr_gen` at 0x18070000 (same GRP1/GRP2 offsets and CPU_INFORM 0x860.. as gs101, from flexpmu_cal_cpu_gs201.h); compatibles `google,gs201-pmu`, `google,gs101-pmu`. CPU1-7 off/on x3 OK; GRP2_INTR_BID_ENABLE sets the bit of the CPU that goes off and clears it on return. C2 idle not tried (no idle-states in the DT).
- USB supplies: done (#175, DTB flashed to slot b 2026-12-28). S2MPG12 regulators in s2mps11.c (10 bucks report-only, scaled by ACPM; 28 LDOs), binding `regulator/samsung,s2mpg12-regulator.yaml`. #175 on the old DTB reads all 38 rails without writing: ldo7m 0.75 V, ldo8m 0.85 V, ldo9m 1.8 V, ldo10m 3.0 V, all on. In use by the PHY/DWC3 since then, USB/NFS OK. The DTS maps them to the PHY/DWC3 by voltage (the exact PHY pin of each rail, `pll` above all, is inferred) and keeps all four always-on.
- pinctrl PERIC0/PERIC1 (IRQ 664/683) with uart0_bus and hsi2c13_bus, and gs201 compatibles for sysreg/usi/uart/hsi2c/dwusb3: done (#175, DTB flashed to slot b 2026-12-28). `lx check -b` is clean, the 3 old warnings are gone. On the phone: UART console up (wire not checked), I2C13 devices answer, pull-ups set on gpp1-2/3 and gpp25-0/1.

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

Display (started 2026-12-28):

- ABL leaves DPP0 -> DECON0 -> DSIM0 running in command mode, framebuffer 0xfac00000, 1080x2400, a8r8g8b8.
- The panel keeps its last frame. ABL masks the DECON0 hardware trigger after the logo (TRIG_CON 0x1c240030 = 0x3070, FRAME_COUNT 0x1c240004 stuck at 5). Setting HW_TRIG_EN and clearing HW_TRIG_MASK_DECON (0x3061) gives 60 frames/s; picture and colours confirmed on the panel.
- `gs201_fbprobe` (0002, never upstream) does this at boot and registers simpledrm. A plain simple-framebuffer node alone would not update the panel; the upstream way is a real DRM driver (DECON, DPP, DSIM, panel s6e3fc5).
