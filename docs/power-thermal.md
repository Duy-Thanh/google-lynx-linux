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
