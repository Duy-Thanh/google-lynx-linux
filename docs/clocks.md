# gs201 clocks: CAL-IF to upstream CCF

Generator: `scripts/calif2clk.py` (draft tables in `clk-gs101.c` style).

    CALIF=~/src/lynx-kernel/private/google-modules/soc/gs/drivers/soc/google/cal-if
    scripts/calif2clk.py $CALIF/gs201 --list
    scripts/calif2clk.py $CALIF/gs201 --cmu TOP --cmu MISC --cmu PERIC0 --cmu APM > /tmp/gs201-clk.c

## Validation against gs101 (mainline 2026-12-06)
Run on `cal-if/gs101`, compared (offset, shift, width) with `clk-gs101.c`:

| CMU | upstream | match |
|-----|----------|-------|
| TOP | 214 | 207 |
| APM | 65 | 63 |
| DPU | 34 | 34 |
| HSI0 | 51 | 50 |
| HSI2 | 60 | 60 |
| MISC | 71 | 70 |
| PERIC0 | 69 | 69 |
| PERIC1 | 39 | 39 |

Misses are mostly PLL_CON0 output muxes missing from gs101 CAL-IF; gs201 CAL-IF has
them (`PLL_CON0_<PLL>_MUX_SEL`) and the script emits them.

## gs201 vs gs101
- CMU_APM base: gs201 0x18000000, gs101 0x17400000.
- CMU_TOP internal offsets differ (gs201 adds PLL_LF_MIF first; PLL_CON0_PLL_SHARED0
  is 0x140 on gs201, 0x100 on gs101). gs101 data cannot be reused as-is.
- Mainline as of 2026-12-06 has no gs201 support.

## Manual work still needed
- Clock names follow a mechanical scheme; align with gs101 naming before upstreaming.
- Cross-CMU parents (e.g. TOP gates feeding *_USER muxes) must become DT clock inputs.
- Q-channels, fixed-rate/factor clocks and CMU options (auto clock gating offsets) are not emitted.