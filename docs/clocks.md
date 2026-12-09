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

## Status on lynx (2026-12-09)
Driver: `kernel/drivers/clk/samsung/clk-gs201.c` (repo overlay, synced into the kernel tree
by `scripts/build-kernel.sh`), bindings `kernel/include/dt-bindings/clock/google,gs201.h`.

| CMU | base | state | verified |
|-----|------|-------|----------|
| TOP | 0x1e080000 | read-only (no clk_regs, no auto gating) | PLL rates = hand-decoded CON3, no orphans |
| PERIC1 | 0x10c00000 | read-only, consumers: sysreg_peric1, USI13/HSI2C13 | USI13 399.36/66.56 MHz, I2C to the TCPC works |

- OSCCLK is 24.576 MHz on lynx (GPA1_DAT bit 6 = 0); CAL-IF would use 26 MHz if set.
- Read-only means `exynos_arm64_init_clocks()` writes nothing; gates are still switched by
  consumers through CCF (seen on USI13). ABL already enables PERIC1 global auto gating
  (CONTROLLER_OPTION 0xf1000000), so enabling `auto_clock_gate` later rewrites the same value.
- `calif2clk.py` fix: IDs of 56+ characters were glued to their value.
- Next CMUs: APM (pinctrl pclk, PMU), HSI0 (real USB clocks instead of the dummies), HSI2 (UFS).
