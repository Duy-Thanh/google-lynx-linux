# S2MPG12 (main PMIC) — state left by ABL

Read over ACPM (channel 2, SPEEDY 0) by the DEV probe-only path in
`drivers/mfd/sec-acpm.c` (`sec_pmic_acpm_dev_pmic_dump`), boot #105,
2026-12-10. Pure reads; INT1..INT5 (read-to-clear) skipped.

Decoding follows the downstream `s2mpg12-regulator.c` descriptor table
(`vsel_mask = n_voltages - 1`, group min/step from `s2mpg12-register.h`).
Downstream limits/opmode from `gs201-pmic.dtsi`; consumers from
`gs201-common.dtsi` / `gs201-ufs.dtsi`.

Enable field: 2-bit masks — 3 = always on, 1/2 = PWREN / sequence
controlled, 0 = off. 1-bit masks (`_7`) — 1 = on.

## Status

| Reg | Value |
|---|---|
| COMMON CHIPID (0x0B) | 0x05 |
| PM STATUS1 / STATUS2 | 0x16 / 0x08 |
| PWRONSRC | 0x80 |
| OFFSRC1 / OFFSRC2 | 0x10 / 0x00 |
| PM_CTRL1..4 | bf d7 30 f0 |

## Bucks (enable = CTRL[7:6], vsel = OUT1, 200 mV + 6.25 mV/step)

| Rail | EN | OUT1 | OUT2 | DT min–max | DT | Notes |
|---|---|---|---|---|---|---|
| BUCK1M | 3 | 537.5 mV | 500 mV | 0.45–1.3 V | AO | DVS (ACPM-managed) |
| BUCK2M | 3 | 575 mV | 500 mV | 0.45–1.3 V | AO | DVS |
| BUCK3M | 3 | 637.5 mV | 500 mV | 0.45–1.3 V | AO | DVS |
| BUCK4M | 3 | 700 mV | 500 mV | 0.45–1.3 V | AO | DVS |
| BUCK5M | 3 | 531.25 mV | 500 mV | 0.45–1.3 V | AO | DVS |
| BUCK6M | 3 | 1.35 V | 1.35 V | 0.45–1.5 V | AO | |
| BUCK7M | 3 | 750 mV | 750 mV | 0.45–1.3 V | AO | |
| BUCK8M | 3 | 881.25 mV | 881.25 mV | 0.45–1.3 V | AO | |
| BUCK9M | 3 | 981.25 mV | 981.25 mV | 0.45–1.3 V | AO | |
| BUCK10M | 1 | 550 mV | 750 mV | 0.45–1.3 V | AO | |

Linux must never set BUCK1M..5M: their voltage follows DVFS in APM.

## LDOs

| Rail | EN | Voltage | DT min–max | DT | Consumer (downstream) |
|---|---|---|---|---|---|
| LDO1M | 1 | 750 mV | 0.45–0.95 V | AO | |
| LDO2M | 1 | 1.8 V | 1.6–1.95 V | AO | |
| LDO3M | 1 | 750 mV | 0.45–0.95 V | AO | |
| LDO4M | 3 | 1.8 V | 1.6–1.95 V | AO | |
| LDO5M | 3 | 750 mV | 0.725–1.3 V | AO | |
| LDO6M | 3 | 1.2 V | 0.725–1.3 V | AO | |
| LDO7M | 3 | 750 mV | 0.45–0.95 V | | HSI0 `vdd_hsi` |
| LDO8M | 3 | 850 mV | 0.725–1.3 V | | USB PP0850_L8M_USB (PLL, USB20, USBDP 0.85 V) |
| LDO9M | 3 | 1.8 V | 1.6–1.95 V | | USB PP1800_L9M_USB (USB20, USBDP 1.8 V) |
| LDO10M | 3 | 3.0 V | 1.8–3.35 V | | USB PP3000_L10M_USB (AVDD33_USB20) |
| LDO11M | 3 | 1.0 V | 0.7–1.3 V | AO | |
| LDO12M | 3 | 1.0 V | 0.7–1.3 V | AO | |
| LDO13M | 1 | 750 mV | 0.45–0.95 V | AO | |
| LDO14M | 3 | 1.8 V | 1.6–1.95 V | AO | |
| LDO15M | 3 | 750 mV | 0.45–0.95 V | AO | |
| LDO16M | 3 | 850 mV | 0.725–1.3 V | AO | PCIe0 PP0850_L16M_PCIE0 |
| LDO17M | 3 | 1.0 V | 0.7–1.3 V | AO | |
| LDO18M | 3 | 1.8 V | 1.6–1.95 V | AO | PCIe0 PP1800_L18M_PCIE0 |
| LDO19M | 0 | (750 mV) | 0.45–0.95 V | | opmode OFF |
| LDO20M | 0 | (1.8 V) | 1.6–1.95 V | AO | |
| LDO21M | 1 | 3.3 V | 2.5–3.3 V | AO | |
| LDO22M | 0 | (1.2 V) | 0.7–1.3 V | | opmode OFF |
| LDO23M | 0 | (1.8 V) | 1.6–1.95 V | | opmode OFF |
| LDO24M | 0 | (1.8 V) | 1.6–1.95 V | | opmode OFF |
| LDO25M | 0 | (1.8 V) | 1.6–1.95 V | AO | |
| LDO26M | 0 | (3.3 V) | 2.5–3.3 V | AO | |
| LDO27M | 1 | 3.025 V | 2.5–3.3 V | | |
| LDO28M | 1 | 1.2 V | 0.725–1.3 V | | opmode OFF |

DT = `regulator-always-on` in `gs201-pmic.dtsi`. LDO20M/25M/26M are
always-on in DT but read as off here: they are presumably switched on
later by the Android driver.

## UFS

UFS VCC is not on the PMIC: downstream uses `ufs_fixed_vcc`, a
`regulator-fixed` on GPIO `gpp0-1` (boot-on, active-high), left enabled by
ABL.

## Consequences for mainline

- Everything USB and UFS need is already on (LDO7M..10M at EN=3, UFS VCC
  boot-on), so no regulator driver is required for the current hardware.
- When regulators are described, start with fixed/always-on descriptions
  of the measured values; never let Linux touch BUCK1M..5M.

## Interrupts (gs201)

Not a GPIO line. Downstream `s2mpg12-irq.c` and boot #106..#108 confirm:

    S2MPG12 --I3C IBI--> APM (VGPIO RX monitor @ 0x18101704)
            --> SYSREG_VGPIO2AP INTC0 (@ 0x182F0000, IPEND @ +0x290)
            --> GIC SPI 72 (INTID 104), level high

`gpa0-6` (`m_pmic_irq`) is only a pinctrl state in downstream; the PMIC node
uses SPI 72.

State left by ABL: COMMON `IBIM1` = 0x20 (bit 0 IRQSRC already unmasked),
`IBIM2` = 0xff, PM `INT1M..INT5M` = 0xff (everything masked). INTC0
`+0x288`/`+0x28C` = 0xffffffff are enables (SPI 72 pends in GICD_ISPENDR3
bit 8 as soon as an IBI arrives).

RX monitor byte 0: bit 0 = main PMIC (`S2MPG12_PMIC_M`), bit 1 = sub PMIC.

Handler order (DEV, `sec-acpm.c`):

1. read INTC0 IPEND and the RX monitor;
2. if main PMIC: read PM `INT1..INT5` (read-to-clear, this drops the IBI);
3. only then write IPEND back to ack.

Downstream acks IPEND first; the still-asserted IBI then re-latches it and
every event produces a second, empty interrupt. Acking last gives exactly
one interrupt per event.

Unmasked so far: PM `INT1M` = 0xfc (PWRONF bit 0 = press, PWRONR bit 1 =
release). The first read after boot returns stale masked bits as well
(seen: `32 09 80 00 00`), which is harmless.

### Mainline irqchip (B7, #133)

`irq-gs201-vgpio2ap.c` owns INTC0 (`reg = <0x182f0280 0x20>`). Register map
found by writing test patterns to an unused bit:

| offset | name | access |
|---|---|---|
| +0x288 | IEN_SET | write 1 = enable, reads the enable mask |
| +0x28C | IEN_CLR | write 1 = disable, reads the enable mask |
| +0x290 | IPEND | latched pending, write 1 = clear |

Line 0 = main PMIC (S2MPG12), RX monitor bit 0 likewise; line 1 is
presumably the sub PMIC (not verified). `gpa0-6` stays in func 2 (routed to
APM); gs101 mainline takes it as EINT, gs201 must not.

