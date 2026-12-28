# Touchscreen (Goodix GT9895)

Driver: mainline `goodix_berlin_spi` (`goodix,gt9895`, fallback `goodix,gt9916`).
Downstream calls the chip `goodix,nottingham`; its product ID reads `9895`.

| Item | Value |
|---|---|
| Bus | SPI0 (`usi0`, 0x10d10000, GIC SPI 690), 10 MHz, mode 0, CS = gpp20-3 (GPIO) |
| Interrupt / reset | gpa7-0 (far_alive, GIC SPI 52), level low / gpp23-2, active low |
| Supplies | VDDIO = S2MPG12 LDO25M 1.8 V, AVDD = LDO26M 3.3 V |

## What it took

1. #200: first transfer timed out. The driver asked for 40 MHz but the USI clock
   stayed at 399 MHz: the PERIC0/1 `USIn_USI` IPCLK gates in clk-gs201.c lacked
   `CLK_SET_RATE_PARENT` (gs101 has it). Fixed for all 17 gates.
2. #201: chip found, no interrupt. The far_alive banks (gpa6, gpa7, gpa8, gpa11)
   had GIC numbers one too high: `IRQ_ALIVE_EINT53` is 52. All 12 alive and
   far_alive banks now match the downstream header.
3. #201: "touch data checksum error". The chip sends 14 bytes per finger, the
   driver assumed 8. It now uses `point_struct_len` from IC_INFO (#202).

## Tested on #202

- Corners, full-height swipe (y up to 2399) and 5 fingers: right positions, no
  axis swap or inversion needed, all contacts released, about 180 reports/s,
  no checksum error.
- 20 display blank cycles; 10 driver unbind/bind cycles (both supplies go off).

## Open

- The SPI bus is shared with the AOC (gph1-0 AP to AOC, gpa8-7 AOC to AP). It
  belongs to the AP as long as the AOC is not started; not described yet.
- Touch stays powered while the display is off (no `panel` link yet).
- System suspend not tested.
