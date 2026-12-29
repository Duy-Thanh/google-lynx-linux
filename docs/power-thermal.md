# P3: power, battery, thermal (status Dec 2026)

Everything below runs on mainline drivers unless marked DEV.

## Battery and charging (MAX77759 on hsi2c_13 = i2c-0)

| Block | Addr | Driver | Notes |
|---|---|---|---|
| TCPC | 0x25 | tcpci_maxim + TCPM | sink only, PD off, 5 V / 1.5 A Type-C current |
| Fuel gauge (m5) | 0x36 | max17042 (`maxim,max77759-fg`) | RSense 5 mOhm (`shunt-resistor-micro-ohms`), no IRQ yet (FG_INT_L = gpa9-3) |
| Top/PMIC | 0x66 | max77759 MFD | INTB = gpa9-4 (Pixel 6: gpa8-3) |
| Charger | 0x69 | max77759-charger | CC 2.27 A / FV 4.30 V (driver defaults, no monitored-battery yet) |
| nvmem | (0x66) | max77759-nvmem + nvmem-reboot-mode | `rebootto bootloader` -> fastboot in ~2 s |

Open:
- FV 4.30 V stops at ~85-90 %. Android uses 4.45 V: needs a correct
  `monitored-battery` before raising it.
- `cycle_count` reads 26701 (raw Cycles register, LSB 1 %?): check.
- FG and charger IRQ paths for alerts; OTG boost (host mode, 1g-b-2).

## SoC temperatures (DEV)

ACPM TMU channel 9, READ_TEMP only (APM keeps owning the TMU), as six
thermal zones: 0 BIG, 1 MID, 2 LITTLE, 3 G3D, 4 ISP, 5 TPU. Critical trip
115 C on all; passive trip 85 C on the CPU zones.

Mainline `drivers/thermal/samsung/acpm-tmu.c` (gs101) would also program
the APM TMU (tz_control, thresholds, interrupts): not used yet.

## CPU DVFS

- ACPM DVFS clocks (`gs101-acpm-clk`, channel 0): gs201 has the same 14
  domains and ids as gs101 (MIF, INT, CPUCL0-2, G3D, G3DL2, TPU, INTCAM,
  TNR, CAM, MFC, DISP, BO).
- cpufreq-dt + schedutil. OPPs = stock Android scaling_available_frequencies:
  CL0 300-1803 MHz, CL1 400-1836 MHz, CL2 500-1826 MHz.
  Android also has CL1 up to 2348 and CL2 up to 2850 MHz; left out until
  better cooling (as turbo-mode OPPs they still counted as cooling states,
  so the first throttle steps did nothing).
- 8 busy loops: temperatures settle at 85-89 C with cpufreq cooling
  (step_wise), drop to ~62 C 5 s after the load stops.

## Not done

- MIF/INT devfreq, GPU DVFS (needs Panthor, P5).
- RTC alarm (needs PMIC irq domain), suspend.

## No charging from a "default USB" Type-C source (found on #143)

On a source that advertises only default USB current (Rp default), TCPM reports
0 mA unless the TCPC driver has `get_current_limit`, which `tcpci_maxim` lacks.
`max77759_charger` then sets `CHG_CNFG_00` mode 0 (off): VBUS is valid, but the
phone runs from the battery (about -390 mA idle). Sources with Rp 1.5 A / 3 A
charge normally. Needs BC1.2 detection or the 500 mA granted at USB enumeration
(dwc3 `vbus_draw`).

## Power domains

Driver: `exynos-pm-domains.c` with the google,gs101-pd series v9 from the list
(`dev/patches/backports`). gs201 has the same registers (PMU + offset, bit 0;
status at +4) and the same EL3 call (0x82000410, D_TZPC base + 0x204) around a
power cycle. Offsets and D_TZPC addresses: downstream `gs201-pm-domains.dtsi`.

| Domains | State |
|---|---|
| g2d, mfc, bo, tpu, aur, csis, pdp, dns, g3aa, ipp, itp, mcsc, gdc, tnr | described, off since #205 + DTB of 2026-12-29 (the bootloader leaves all 22 on) |
| disp, dpu | on, not described yet: the display drivers have to restore everything first |
| hsi0 (USB), hsi2 (UFS), g3d, embedded_g3d, aoc, eh | on, not described yet |

`pd_ignore_unused` is gone from the command line. After the change display,
touch, UFS, USB, charging and thermal work as before. The power saved is not
measured: the battery was in its constant voltage phase.

Before upstreaming: the `google,gs201-dtzpc` nodes have no `clocks`, because
the CMUs of these blocks have no driver; the binding was relaxed for that.
