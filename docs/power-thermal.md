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

## Battery temperature (was a constant 22 C, fixed 2026-12-29)
max170xx_battery always reported 22.0 C: TEMP (0x08) stays at 0x1600, also during 15 min of
heavy GPU load with the SoC at 83 C. CONFIG (0x1d) = 0x2350 is the reset
value and has TEX (bit 8) set: the host must supply the temperature, nobody does. Until T1 the
kernel could not see a hot battery, neither for thermal limits nor for charging.

Cause: mainline max17042 leaves the MAX77759 gauge at its reset values. Downstream loads,
from gs201-lynx-battery-data.dtsi, CONFIG 0x4217 (TEX off, thermistor bias on), TGain
0xED51, TOff 0x1EBA, TCurve 0x0014 and MiscCfg 0x3870; then the gauge measures the pack
thermistor itself. AIN0 (0x27) already changes (0x5942 just after the GPU soak, 0x6302 ten
minutes later). With (AIN0 * TGain / 16384 + 2 * TOff) / 256 that is about 35 and 32.5 C;
checked against the 10k thermistor table of the MAX1726x user guide (UG6597): 22.5..24.1 C
at a ratio of 50 %, which is 25 C, so good to about 3 C.

T1 DONE (#217 in boot_b, vkb-220-btemp.img): 33.8 C after boot (estimate from AIN0 31.3),
34.6 C after 2 min of GPU load; capacity and charging unchanged. New property
`maxim,thermistor-coefficients` (TGain, TOff, Curve) for maxim,max77759-fg; max17042 writes
them at probe, sets TEN + ETHRM and clears TEX in CONFIG. The values are the same for all
four lynx packs downstream. Everything else in CONFIG stays as it is.
The mainline charger driver sets no temperature limit; it only reports the state in which the
charger IC suspends by itself because of the battery thermistor (SUSP_BATT_THM). Whether
that protection is active on lynx is unknown.

## T2: charging by battery temperature (DONE 2026-12-29, #218 in boot_b)
Images: #218 boot-218-chgtemp.img, vkb-221-chgtemp.img.

lynx uses the table of downstream gs201-cloudripper-battery.dtsi (included by
gs201-lynx-common.dtsi). Current in % of 4300 mAh, by charge voltage:

| Battery | up to 4.20 V | up to 4.30 V | up to 4.45 V |
|---|---|---|---|
| < 0 C or >= 55 C | no charging | | |
| 0..10 C | 30 (1290 mA) | 10 | 0 |
| 10..20 C | 50 | 30 (1290 mA) | 30 |
| 20..42 C | 100 | 70 (3010 mA) | 50 |
| 42..46 C | 80 | 50 (2150 mA) | 50 |
| 46..48 C | 50 | 50 | 0 |
| 48..55 C | 30 | 0 | 0 |

Before T2 mainline used 2267 mA / 4.30 V at any temperature, more than this table allows
below 20 C and above 42 C.

T2 stays inside the table and is stricter when hot:

| Battery | Charging |
|---|---|
| < 0 C, >= 46 C, or no reading | off (mode 0x4, BUCK_ON), USB still feeds the phone |
| 0..20 C and 42..46 C | 1267 mA, 4.20 V |
| 20..42 C | 2267 mA, 4.30 V as before |

- 2 C hysteresis towards normal, checked on every Type-C event and every 10 s.
- Uses the existing power_supply_battery_info fields (temp_min/max, temp_alert_*,
  alert_*_temp_charge_*); new are four DT properties in battery.yaml for the last ones.
- Boards without operating-range-celsius behave as before.
- The charger's own JEITA block is enabled (CNFG_08 = 0x05, reset value) but its
  warm/cool actions are off and its trip temperatures are not documented: at best a backstop.
- Not covered: during system suspend nothing polls the temperature.
- Tested with `dev/tools/chg-temp-test.sh` (shifts TOff of the gauge, restores it): all
  zones, both hysteresis directions and an unbound gauge give the right mode, current,
  voltage and health.
- Seen: with the limit at 4.20 V and the battery above it (4.26 V) the battery feeds part of
  the phone, 60..330 mA, until it is down to 4.20 V, although USB is connected; status still
  says "Charging" in the cool/warm zones then.
