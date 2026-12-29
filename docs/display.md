# Display: survey before the real DRM driver (2026-12-28)

Sources: registers read on the phone (kernel #177, state left by ABL), the
downstream `google-modules/display/samsung` (cal_9845 + cal_9855 overrides for
gs201), `panel-samsung-s6e3fc5.c`, mainline 7.4-rc6 `drivers/gpu/drm`.

## Pipeline used by ABL

    framebuffer 0xfac00000 -> DPP0 (DMA 0x1c0b0000) -> DECON0 (0x1c240000)
      -> DSC, 2 slices -> DSIM0 (0x1c2c0000) -> D-PHY (0x1c2e0100) -> s6e3fc5

| Read back | Value | Meaning |
|---|---|---|
| DECON0 version 0x000 | 0x06020000 | |
| DECON0 GLOBAL_CON 0x020 | 0x113 | command mode, enabled |
| DECON0 TRIG_CON 0x030 | 0x3070 | HW (TE) trigger off and masked by ABL |
| DSIM0 version 0x000 | 0x02060000 | |
| DSIM0 RESOL 0x03c | 0x09600168 | 2400 lines, 360 = 1080 / 3: compressed (DSC 24 -> 8 bpp) |
| DSIM0 CPRS_CTRL 0x074 | 0xa | 2 slices, multi-slice packet |
| DSIM0 SLICE01 0x078 | 0x021c021c | 540 + 540 pixels |
| TE pin gpp0-3 | function 2 | already routed to DECON |

Panel: 4 lanes, HS clock 1102 MHz (PMSK 2/0xb3/2/0x5cab), 60/90 Hz, brightness
0-4095 through DCS, reset gpa7-1, VCI = S2MPG12 LDO27, VDDI = S2MPG13 BUCKA.

## What mainline has

| Block | Mainline | Verdict |
|---|---|---|
| DECON | exynos7_drm_decon.c, exynos5433_drm_decon.c: older register layouts; exynos7 is video mode only | new driver |
| DPP (one DMA + pixel processor per layer) | none | new driver |
| DSC encoder in DECON | none; common code in drm_dsc_helper | new, with the common helper |
| DSIM | bridge/samsung-dsim.c, table driven per SoC (exynos7870 is closest) | extend: new register offsets, DSC, fractional PLL |
| MIPI D-PHY | phy-exynos-mipi-video.c only switches power/isolation | extend or new; the timing registers are in the DSIM node downstream |
| Panel | s6e3fc2x01, s6e3ha8 as models | new panel driver |
| CMU_DPU | clk-gs101.c has one (not for gs201) | add CMU_DPU + CMU_DISP to clk-gs201.c |
| Power domains | none for gs201 | keep on (pd_ignore_unused) at first |
| SysMMU | 3 DPU SysMMUs, bypassed by ABL | contiguous buffers first |

No gs101 DECON/DPP driver was found in this tree or in a short web search
(not a full lore.kernel.org search). gs101 upstream uses simple-framebuffer and
has the same masked-trigger problem.

## Plan

1. CMU_DPU, CMU_DISP: done (#178, DTB flashed 2026-12-28). Both run at
   399.36 MHz (DISP/DPU NOC), pclk 199.68 MHz; ABL had already enabled automatic
   clock gating; the driver adds DRCG (DPU 0x81ffffff, DISP 0x80003ffe read
   back). 60 frames/s, no oops.
2. DECON + DPP DRM driver that takes over the running pipeline: ABL keeps DSIM,
   DSC and panel set up, the driver only changes the framebuffer address and
   waits for frame start/done. Goal: KMS with page flips, no simpledrm.
   - 2.1 interrupts: done (#179, DTB flashed 2026-12-28), gs101_drm_decon.c and
     gs101_drm_dpp.c. In 5 s: 302 frames, 302 frame-start, 301 frame-done, 301 DPP
     frame-done, 0 errors, also while scrolling the console.
   - 2.2 change the DMA address: done (#181): 600 page flips in 9987 ms, interval
     16.63..16.70 ms, the DPP shadow address follows every time, 0 errors.
     Buffers from the default CMA area (32 MiB at 0xfdc00000). DPP address
     register + DECON SHD_REG_UP_REQ (windows + global), taken over at frame start.
   - 2.3 DRM/KMS: done (#183). exynos-drm with one CRTC, one XRGB8888 plane and a
     fixed 1080x2400@60 DSI connector; fbcon runs on it, simpledrm is gone. ABL uses
     DECON window 5 in copy mode, so alpha is ignored. `kmsflip` (dev/tools, no
     libdrm): 600 page flips in 9.977 s, interval 16.64..16.67 ms, 0 errors.
     Limits: window, format, DSC, DSIM and panel stay as ABL set them; turning the
     CRTC off only stops new frames, the panel keeps the last picture; the trigger
     always runs, so 60 frames/s even when idle.
3. DSIM command path + panel driver: read the panel ID, then brightness.
   Done (#184, #185): panel ID 4e 80 80, brightness 20/300/2047 written and read
   back, fb blank/unblank stops and restarts the frames, page flips stay at 60 Hz.
     Limits: blank only sends display off, the panel stays powered; DSC, D-PHY and
     the panel init sequence are still what ABL left.
4. Full init: DSC, D-PHY, panel power on/off.
   4.1 Done (#186): S2MPG13 regulator driver. All 42 outputs read inside the
       downstream ranges, BUCKA (panel VDDI) 1.85 V. BUCKA is always on, also
       downstream, so panel power off = reset (gpa7-1) + LDO27.
   4.2 Done (#188): far_alive pinctrl node, panel reset-gpios = gpa7-1. The
       bootloader leaves the pin not driven as an output and it reads high (reset
       released); the driver does not change it.
   4.3a/b Done (#189): sleep in/out, and reset + full panel init, on every
       unprepare/prepare. The PPS made by the DRM DSC helpers is byte for byte
       the downstream one. 60 frames/s again after each cycle.
   4.3c DSIM + D-PHY setup by Linux, then LDO27 off. Source: downstream
       cal_9845/dsim_reg.c (the one gs201 builds; cal_9865 is Zuma).
       c1 done: dev/tools/dphy_expect.py computes 84 DSIM/D-PHY registers and
       compares them with ABL's: 81 match, the whole D-PHY among them. ABL
       differs in CONFIG (0x04887cff: burst and HSE bits, video mode only) and in
       the TE timers (0x84 = 0x40, 0x88 = 0x2a82306d).
       c2 done (#198): the link is turned off with the output and set up again by
       phy-gs101-mipi-dphy.c + gs101_drm_dsim.c, 20 cycles and page flips clean.
       What it took:
       - CONFIG.CPRS_EN is ignored until SFR_CTRL.SHADOW_EN is set;
       - the DECON fetches a frame ahead, so it has to be stopped before the link
         goes down and started before the panel sends TE (DSIM then takes no
         command until it got a frame);
       - the lane reset is at 0x1c221008 (sysreg_disp + 0x1008), not 0x1c220008.
         With the wrong one the panel reports error 0x8004 (EoT sync).
       c3 done (#199): the panel driver turns VCI (LDO27) off with the panel and
       on again before the reset, 20 cycles clean. VDDI (BUCKA) stays on.
5. 90 Hz: 5a done (#203), a second mode in the panel driver; 60 Hz stays the
   default and a switch is a full modeset. Measured with `kmsflip N Hz`:
   16.65-16.68 ms at 60 Hz, 11.07-11.10 ms at 90 Hz, 10 switches each way, 0
   errors. Same link rate and DPU clock. Looks right on the
   phone. 5c (switch without blanking) is open: struct drm_panel_funcs has no
   callback for it, so it needs a change of the DRM core first.
6. Power domains DISP and DPU (step 6c), survey done:
   - Everything in the blocks is lost. The link, D-PHY and panel are set up by
     Linux already, but DECON, window, DSC and DPP still run on what the
     bootloader wrote. In the ranges the downstream driver dumps, 168 of 702
     registers are not zero (dump: build/b1/dpu-golden-abl.txt), reset values
     and the unused DSC2 included. That is the reference for our own setup.
   - The three S2MPUs of the DPU (0x1c160000, 0x1c170000, 0x1c180000) block all
     DMA after power on according to the comments of the downstream pKVM driver;
     without a hypervisor it writes CTRL0 = 0 on every resume. Now CTRL0 reads
     0. There is no S2MPU binding or driver in mainline 7.4.
   - The SysMMUs are off (CTRL = 0), buffers are physically contiguous.
   6c1 done (#207): the driver sets up DECON, window 5, both DSC encoders and
   DPP0 on every enable. 463 of 465 compared registers match the bootloader's;
   the other two are PPS initial_dec_delay (526 as in the downstream formula and
   in the PPS of the panel, the bootloader has 436). With the 54 registers wiped
   while the display was off, it comes back with the right frame rate.
   Not written by us, to check after a real power cycle: the non-secure flags of
   the windows and DSCs (win + 0x0, DSC + 0x8) and DSIMIF_TE_TIMEOUT_CON.
   Steps: 6c1 full setup of DECON/DSC/DPP by the driver, domains still on;
   6c2 S2MPU; 6c3 runtime PM of the display drivers and the CMUs; 6c4 describe
   the domains (new DTB) and let them go off with the output.
   6c2 done (#208): gs101-s2mpu.c clears CTRL0 on every runtime resume. The S2MPU
   is the access controller of the DPP, so the driver core resumes it first.
   6c3 done (#208): runtime PM in DPP, DECON, DSIM, D-PHY and in CMU_DPU/CMU_DISP.
   With the display off the four devices are suspended; the CMUs stay active as
   long as the syscon driver keeps the sysreg clocks prepared.
   The CMU save lists hold every register the downstream driver saves,
   CONTROLLER_OPTION and the QCH_CON registers included.
   6c4 done (#210, DTB flashed): pd_disp (0x2280), pd_dpu (0x2200, child of
   pd_disp), their D_TZPCs, three S2MPUs. DECON, DSIM and the D-PHY are in DISP,
   the DPP is in DPU; the downstream DT puts all of the DECON node in pd_dpu,
   here the runtime PM link from DECON to the DPP does the same.
   With the display off both domains read off (status 0) and it comes back at 60
   and 90 Hz, 20 more off/on cycles without errors. Against the bootloader dump 3
   of 465 registers differ: the two initial_dec_delay above and DPP_COM_LC_CON
   (0x1c0d0020), which the bootloader had set to 1 and is 0 after a power cycle.
   Never read a register of these blocks while the display is off: they have no
   power then. Power saving not measured: the phone was on the charger.
   The sysreg clocks: a syscon regmap keeps its clock prepared forever, which
   would keep the CMU and the domain on. clk/samsung/clk.c now creates the regmap
   of the sysreg without clock handling (device_node_to_regmap()); the clock is a
   gate of the same CMU and the hardware ungates it on access. This replaces the
   DEV removal of the clocks properties from the dev DTS (#211, DTB flashed).
7. SysMMU, survey done (touch was done first, see touch.md):
   - Three SysMMUs in DPU: 0x1c100000 (layers 0/1, the one DPP0 uses), 0x1c110000,
     0x1c120000; non-secure IRQs SPI 280, 283, 286. All off now.
   - Read on the phone: version 0x80200001 = v8.1, CAPA0 0x41085800, CAPA1
     0x0000e0a1: VM register layout, no BLOCK mode. exynos-iommu.c in 7.4 has both
     (sysmmu_v7_vm_variant, no_block). The page table entries are the same.
     So no new driver. CONFIG_EXYNOS_IOMMU is not set yet.
   - Differences to the downstream driver, to watch in the test: TLB prefetch
     settings per layer (not in mainline), CTRL bit 5 (set at reset, mainline
     clears it), QoS override bit in CFG, 32-bit instead of 36-bit IOVA (enough,
     the DPP has a 32-bit DMA mask).
   - The page table walks go through the S2MPU as well: the SysMMU needs it open.
   - Hand-over: a frame read from the bootloader's buffer with the SysMMU on
     would fault, and exynos-iommu panics on a fault. The bootloader leaves the
     DECON trigger masked, so no frame should run before our first enable.
   - DECON must call exynos_drm_register_dma(), or buffers stay contiguous.
   Done (#212 driver and config, #213 with the new DTB): DPP0 reads through
   sysmmu_dpu0 (buffer at IOVA 0xff000000, CTRL 0x5, page table set), restored
   after every power cycle, no faults. Buffers of user space no longer come from
   the CMA pool; only the fbdev one still asks for contiguous memory.
   TLB prefetch: with 8 processes writing to memory as fast as they can, 90 Hz
   drops frames (270 flips in 4.0 s instead of 3.0 s), with iommu.passthrough=1
   just the same (4.1 s). So it is not the SysMMU but the memory bandwidth or
   the bus priority (the memory clock and QoS are not managed yet). No drops
   with 4 such processes, 8 busy CPUs or UFS reads.
   Soak of 15 minutes on #213: 27 rounds of 60 Hz, 90 Hz with UFS reads, 135
   power offs of DISP/DPU and NFS writes; no dropped frame, no kernel message,
   40 C at most.

