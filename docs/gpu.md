# GPU (Mali-G710) - G1-G4 done 2026-12-29

Plan: mainline `panthor` (already built as a module) + Mesa panfrost/panvk.
Sources: downstream `gs201-gpu.dtsi`, `gs201-pm-domains.dtsi`, `gs201-s2mpu.dtsi`,
`gs201-pmic.dtsi`, kbase `platform/pixel/`, cal-if `flexpmu_cal_local_gs201.h`.

| Item | Value |
|---|---|
| Registers | 0x28000000 + 0x480000 |
| Interrupts (GIC SPI, level high) | job 329, mmu 330, gpu 328 |
| Power domains | pd_g3d (PMU 0x1e00, "top"), child pd_embedded_g3d (PMU 0x2000, "cores") |
| DTZPC save/restore SMC | g3d 0x27f10204 (dtzpc 0x27f10000); none for embedded_g3d |
| Clocks (ACPM DVFS) | G3DL2 = id 6 (L2/top, 302..996 MHz), G3D = id 5 (shaders, 202..848 MHz) |
| CMU_G3D | 0x27f00000, saved/restored over power off downstream |
| Rails (S2MPG13) | BUCK2 VDD_G3D, BUCK8 VDD_G3D_L2, LDO1 VDD_G3D_M; always-on downstream |
| S2MPU | 0x20080000 (block NOCL1A), SPI 623, always-on, no power domain |
| Coherency | none declared downstream, so no `dma-coherent` |
| Firmware | expected `arm/mali/arch10.8/mali_csffw.bin` (linux-firmware) |

Read on the running 7.4 kernel (boot_b): PMU 0x1e04 = 1 and 0x2004 = 1, both domains are on
after boot. BUCK2 (S) = 550 mV, BUCK8 (S) = 550 mV. GPU registers were NOT read.

## Gaps
1. S2MPU: handled by `google,gs101-s2mpu` as for the display; CTRL0 reads 0 after boot
   (the driver clears it at probe, so what ABL leaves there is not known).
2. panthor fails to probe without an OPP table, and scales only the `core` clock.
   gs201 has two DVFS clocks: core = G3DL2, stacks = G3D at a fixed rate at first.
3. panthor attaches the power domain list itself when there is more than one.
4. pd_embedded_g3d has no DTZPC SMC, so it needs no `samsung,dtzpc`.
5. CMU_G3D is not in clk-gs201.c. Needed before pd_g3d may be switched off.
6. Mesa 26.2.7 lists G610 (10.8.7) and G310 (10.12.4) for v10, but not G710
   (product major 2). GPU_ID read: 0xa862 = arch 10.8, product 2, so one
   model-table line PAN_PROD_ID(10, 8, 2) is needed.
7. Downstream issues SMC_PROTECTION_SET(PROT_G3D) for secure rendering only.

## Steps
- G1 DONE: gpu (one OPP, 302 MHz) and s2mpu_g3d (vkb-216-gpu.img, kernel #215).
  panthor reads GPU_ID, firmware boots.
  The power domains are left out on purpose: once described, genpd would switch
  them off while panthor is not loaded, and CMU_G3D (gap 5) would lose its setup.
  Undescribed, they stay on as ABL left them. They come with G4.
  panthor is a module, loaded by hand, so a hang cannot turn into a boot loop.
  Before the test both ACPM clocks read 151 MHz.
- G2 DONE: own Mesa 26.2.7 build in /opt/mesa-g710, off-screen test, kmscube.
- G3 a: six OPPs with two clocks (L2/top + shader), panthor patch that scales both;
  DONE (vkb-217-opp.img, build/b1/gpu3). b DONE: every OPP tested with
  panthor-fixed.ko (no automatic scaling), see below. c DONE with #216 (fastboot boot) + vkb-218-cool.img.
  d DONE (opp-suspend, vkb-219-susp.img; #216 in boot_b).
- G4 CMU_G3D save/restore + runtime power off: done with kernel #220 and vkb-222-gpupd.img,
  after a fix of the power domain driver (see "G4 hang", "G4 results").

## G1 result (2026-12-29)
Mali-G710 id 0xa862 r0p0, 7 shader cores (shader_present 0x1110055), L2 and tiler 1.
CSF firmware interface v1.5.0. Core clock 151 -> 302 MHz, shader clock stays 151 MHz.
`dev/tools/gpu1.sh`: 30/30 runtime suspend/resume, 10/10 rebinds, no errors; reg.sh fine.
DRM nodes: panthor = card1 / renderD129.

Load by hand (modules in /root/gpu on the phone):

    echo -n /newroot/lib/firmware > /sys/module/firmware_class/parameters/path
    cd /root/gpu; for m in drm_exec gpu-sched drm_gpuvm panthor; do insmod $m.ko; done

The path is needed because the kernel looks up firmware in the initramfs root, not
in the chroot. "no regulator (mali) found" in the log is expected.

`sh /root/gpu/load.sh` on the phone does the two lines above.

## G2 result (2026-12-29)
Alpine 3.25 ships Mesa 26.3.2, which has no G710 either. `dev/mesa/0001-*.patch` adds
PAN_PROD_ID(10, 8, 2) with the G610 values (checked, see below).
Built on the PC with clang against an Alpine arm64 sysroot (`~/lynx-ws/build/mesa`,
`dev/mesa/build-arm64.sh`; needs a native `panfrost_compile` first). The phone's Alpine
packages are untouched; `. /opt/mesa-g710/env` selects this Mesa.

- renderer "Mali-G710 MC7 (Panfrost)", OpenGL ES 3.1
- `gltest` (`dev/tools/gltest.c`, 512x512, every pixel compared): 7101 rounds, 0 wrong
- `kmscube -D /dev/dri/card0`: 10800 frames at 60.04 fps, 41 C, no GPU errors
- gpu1.sh and reg.sh fine afterwards
- kmscube stops at any stdin input: run it as `sleep 1000 | kmscube ...` over serial

Open: Vulkan (panvk) built but untested, needs vulkan-loader on the phone; heavy load
and higher clocks (G3); send the Mesa line upstream.

### Check of the G710 model values
G610 is the same core with fewer cores: Arm's libGPUInfo has the same per-core numbers
for 0xa002 and 0xa007, and kbase uses the tODx feature and issue tables for both.

| Value | Status |
|---|---|
| pixel 4, texel 8, FMA 64 | match Arm's G710 developer overview and libGPUInfo |
| colour tile buffer 32 KiB | 32x32 tile x 256 bit (Arm data sheet) = 32 KiB, and measured |
| depth tile buffer 16 KiB | not documented; measured to be not too large, upper limit unknown |
| varying 16, cvt 64, sfu 16 | only as good as the G610 entry; used for shader statistics only |

Measured with `dev/tools/tibtest.c` (1..4 targets, up to RGBA32F, 4x MSAA, depth). Mesa
uses half of the declared size. Declared colour size x2: still right. x4: 4 of 18 cases
wrong (all >= 128 byte/pixel), so the real size is 32 KiB. Depth x4: still right, but the
tile is then capped at 32x32, so this gives only a lower limit.

## G3b result (2026-12-29): ACPM raises the voltage by itself
The ACPM firmware keeps its rate/voltage table, already adjusted for this very chip, in
the APM SRAM at 0x18531000 (`dev/tools/fvmap.sh 5` = G3D, `6` = G3DL2, read only; format
in downstream cal-if/fvmap.h). Rails read live from the PMIC under load:

| L2 / shader MHz | BUCK8S (L2) table = measured | BUCK2S (shader) table = measured |
|---|---|---|
| 302 / 251 | 531.25, measured 550 | 518.75, measured 550 |
| 470 / 351 | 562.5 | 550 |
| 603 / 471 | 606.25 | 575 |
| 750 / 572 | 643.75 | 600 |
| 885 / 701 | 693.75 | 631.25 |
| 996 / 848 | 712.5 | 687.5 |

`dev/tools/gpu-opp-step.sh`: 6000 gltest rounds + tibtest at each OPP, 0 wrong pixels, no
kernel messages, 49 C at most. gltest is a light load, so heat is still to be tested (d).
/root/gpu/load.sh now loads panthor.ko with automatic scaling.
Loading panthor now gives two WARNINGs (assert_single_clk) and "Failed to register cooling
device": dev_pm_opp_of_register_em() (drivers/opp/of.c) and devfreq_cooling.c use the
single-clock OPP lookups. Fixed in #216 (indexed lookups).

## G3c/G3d result (2026-12-29, kernel #216)
- Cooling device `devfreq-28000000.gpu`, 5 states. With emul_temp rising from 86 to 94 C
  the GPU goes 996 -> 885 -> 750 -> 603 -> 470 -> 302 MHz and back up when it falls;
  at a constant 90 C step_wise stays one step down (by design).
- simple_ondemand: kmscube holds 60 fps at 302 MHz, heavy load goes straight to 996.
- `dev/tools/gpu-soak.sh`, 15 min of `glburn` (1080x2400, 96-step shader): 34301 frames,
  38 fps (12.4 at 302 MHz), 687 checks bit-identical to the 302 MHz frame, GPU 83 C at
  most, so the 85 C trip was never reached; no kernel messages.
- Found: with the GPU suspended devfreq stops at the last OPP (996 MHz, 712 mV). Fix:
  `opp-suspend` on the 302 MHz OPP (vkb-219-susp.img): back at 302 MHz /
  550 mV one second after the load, 20/20 short bursts.
- Found: the battery temperature is not real, see power-thermal.md. The 45 C battery
  stop of the soak could therefore never trigger.

## G4 design (2026-12-29)
Live values before (`rd32`, GPU on): CMU_G3D option 0x0800/0x0804 = 0xf1000000 (automatic
gating on), PLL_CON3 = 0xa0a30402 / 0xa0620401 = 250.4 / 301.1 MHz, top mux on the L2 clock,
sysreg DRCG/MEMCLK = 0. So the bootloader's setup is complete; it only has to survive.

- `google,gs201-cmu-g3d`: the 46 CMU registers of downstream g3d_save, same order. Nothing
  is changed at probe. On suspend bit 24 of the option register is cleared as downstream.
  No sysreg: both registers are at their reset value 0.
- pd_g3d (PMU 0x1e00, DTZPC SMC 0x27f10204) with child pd_embedded_g3d (0x2000, no SMC).
- The GPU gets `coregroup` = DOUT_CLK_G3D_L2_GLB. Enabling it resumes the CMU, which
  restores PLLs and muxes, before panthor sets an OPP or touches the GPU.
- Order on: g3d, DTZPC, embedded_g3d, CMU restore, OPP, GPU. Downstream restores the CMU
  before embedded_g3d is on. 46 registers read back equal after a power cycle.
- panthor: no OPP change and no rate query while suspended. cpufreq-like limits (thermal,
  sysfs) could otherwise make ACPM write the PLLs of a powered off block. Reading
  /sys/kernel/debug/clk/clk_summary resumes the CMU, that was the reproducer of the hang.
- The domains stay on until panthor has been loaded once (genpd sync_state).
- ACPM switches BUCK2S (shaders) off by itself with the domains (S2MPG13 B2S_CTRL 0x38, on
  0xf8): regulator state "disabled" when idle, "enabled" when on. BUCK8S stays on at 550 mV.

## G4 hang (2026-12-29)
Kernel #219 + vkb-222: the first power cycles were fine, then the phone reset between 50
and 75 cycles. Reset reason in the klog partition: APM Watchdog (the ACPM firmware hung).

- ACPM log, normal cycle: on = group 0x40 (g3d), then 0x100 (embedded_g3d); off = 0x100,
  then 0x40. In the hang only 0x40 went on and, 1.5 ms later, off. ACPM then stops with
  "pdn_err 10", waiting for bit 6 of PMU 0x18062024 (EMBEDDED_G3D + 0x24).
- Cause: exynos-pm-domains.c waited only ~1 ms for the status bit. ACPM needs 0.97 ms to
  switch g3d on (it ramps BUCK2S up first), embedded_g3d 0.52 ms. After a timeout the driver
  switches g3d off again while ACPM is still switching it on, and ACPM hangs on that.
  Downstream waits at least 5 ms.
- Evidence: reading clk_summary with the GPU off failed with ETIMEDOUT right before the
  resets of #219, once with vkb-222 (3rd read) and once with vkb-223.
- Wrong theories before that: order of CMU and cores, and "g3d must not be switched without
  its child" (vkb-223, dropped). Two reads with g3d alone had worked.
- Fix: wait up to ~10 ms (kernel #220), DTB unchanged (vkb-222).
- Tool: `dev/tools/acpmlog.c` prints the live ACPM log from the APM SRAM (read only).

## G4 results (2026-12-29, #220 + vkb-222)
- 300 reads of clk_summary with the GPU off (`gpu-pd-clk.sh`): 0 errors (#219: hung at 3).
- 200 power cycles with a checked picture, 100 limit changes while off without waking the
  GPU, 30 suspend/resume, 10 rebinds (`gpu-pd-cycle.sh`): all fine.
- 15 min of load and idle in turns (`gpu-pd-soak.sh`): 100/100 rounds bit-exact and really
  off afterwards, GPU max 68 C, battery max 31.3 C, 0 kernel errors.
- 20 s idle: GPU active 0 ms. reg.sh fine. Power saving not measured.

## System Mesa 26.3.2 + G710 (2026-12-30)
Replaces /opt/mesa-g710. Alpine's Mesa version, built on the PC with
dev/mesa/build-arm64.sh (GLX on, panfrost + softpipe + panvk) and copied over
the files of the mesa packages in /usr/lib. Why: Alpine's libGL loaded Alpine's
libgallium before our libEGL (26.2.7) and GTK4 segfaulted.
The G710 line is upstream (commit 6bbef641, Mesa 27.0-devel), nothing to send.
Checked: Phosh, three GTK apps, GTK4 gl and vulkan renderers, vulkaninfo
(Mali-G710 MC7, panvk). Not checked: soak, Vulkan beyond that.
Undo on the phone: `apk fix mesa mesa-egl mesa-gbm mesa-gl mesa-gles`
(needs network), or unpack the backup tar made before the install.

