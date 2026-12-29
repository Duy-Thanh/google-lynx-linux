// SPDX-License-Identifier: GPL-2.0-only
/*
 * Common Clock Framework support for Google gs201 (Tensor G2).
 *
 * DRAFT, generated from the downstream CAL-IF tables by scripts/calif2clk.py
 * (google-lynx-linux) and modelled on clk-gs101.c.
 *
 * All CMUs use automatic clock gating like gs101.
 */

#include <linux/clk-provider.h>
#include <linux/mod_devicetable.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#include <dt-bindings/clock/google,gs201.h>

#include "clk.h"
#include "clk-exynos-arm64.h"
#include "clk-pll.h"

/* NOTE: Must be equal to the last clock ID increased by one */
#define CLKS_NR_TOP	(CLK_GOUT_CLKCMU_AUR_AURCTL + 1)
#define CLKS_NR_DPU	(CLK_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_PCLK + 1)
#define CLKS_NR_G3D	(CLK_DOUT_CLK_G3D_TOP + 1)
#define CLKS_NR_DISP	(CLK_GOUT_BLK_DISP_UID_SYSREG_DISP_IPCLKPORT_PCLK + 1)
#define CLKS_NR_APM	(CLK_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_DBGCORE_IPCLKPORT_CLK + 1)
#define CLKS_NR_HSI0	(CLK_CLK_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_SUSPEND_CLK_26 + 1)
#define CLKS_NR_HSI2	(CLK_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_LH_IPCLKPORT_CLK + 1)
#define CLKS_NR_MISC	(CLK_CLK_BLK_MISC_UID_LH_AXI_SI_P_GIC_CU_IPCLKPORT_I_CLK + 1)
#define CLKS_NR_PERIC0	(CLK_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_LH_IPCLKPORT_CLK + 1)
#define CLKS_NR_PERIC1	(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK + 1)

/* Status of a gate in automatic mode is in its debug register */
#define GS201_GATE_DBG_OFFSET	0x4000

/* Dynamic root clock gating and memclk gating, in the sysreg of each block */
#define GS201_DRCG_EN_OFFSET	0x104
#define GS201_MEMCLK_OFFSET	0x108

static const unsigned long drcg_memclk_sysreg[] __initconst = {
	GS201_DRCG_EN_OFFSET,
	GS201_MEMCLK_OFFSET,
};

static const unsigned long drcg_sysreg[] __initconst = {
	GS201_DRCG_EN_OFFSET,
};

/* ---- CMU_TOP ----------------------------------------------------------- */

/* Register Offset definitions for CMU_TOP (0x1e080000) */
#define CMU_CMU_TOP_CONTROLLER_OPTION 0x0800
#define PLL_LOCKTIME_PLL_LF_MIF                         0x0000
#define PLL_LOCKTIME_PLL_SHARED0                        0x0004
#define PLL_LOCKTIME_PLL_SHARED1                        0x0008
#define PLL_LOCKTIME_PLL_SHARED2                        0x000c
#define PLL_LOCKTIME_PLL_SHARED3                        0x0010
#define PLL_LOCKTIME_PLL_SPARE                          0x0014
#define PLL_CON0_PLL_LF_MIF                             0x0100
#define PLL_CON3_PLL_LF_MIF                             0x010c
#define PLL_CON0_PLL_SHARED0                            0x0140
#define PLL_CON3_PLL_SHARED0                            0x014c
#define PLL_CON0_PLL_SHARED1                            0x0180
#define PLL_CON3_PLL_SHARED1                            0x018c
#define PLL_CON0_PLL_SHARED2                            0x01c0
#define PLL_CON3_PLL_SHARED2                            0x01cc
#define PLL_CON0_PLL_SHARED3                            0x0200
#define PLL_CON3_PLL_SHARED3                            0x020c
#define PLL_CON0_PLL_SPARE                              0x0240
#define PLL_CON3_PLL_SPARE                              0x024c
#define CLK_CON_MUX_MUX_CLKCMU_AUR_AUR                  0x1000
#define CLK_CON_MUX_MUX_CLKCMU_AUR_AURCTL               0x1004
#define CLK_CON_MUX_MUX_CLKCMU_AUR_NOC                  0x1008
#define CLK_CON_MUX_MUX_CLKCMU_BO_NOC                   0x100c
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK0                 0x1010
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK1                 0x1014
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK2                 0x1018
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK3                 0x101c
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK4                 0x1020
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK5                 0x1024
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK6                 0x1028
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK7                 0x102c
#define CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST                0x1030
#define CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST_OPTION1        0x1034
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL0_DBG               0x1038
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL0_SWITCH            0x103c
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL1_SWITCH            0x1040
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL2_SWITCH            0x1044
#define CLK_CON_MUX_MUX_CLKCMU_CSIS_NOC                 0x1048
#define CLK_CON_MUX_MUX_CLKCMU_DISP_NOC                 0x104c
#define CLK_CON_MUX_MUX_CLKCMU_DNS_NOC                  0x1050
#define CLK_CON_MUX_MUX_CLKCMU_DPU_NOC                  0x1054
#define CLK_CON_MUX_MUX_CLKCMU_EH_NOC                   0x1058
#define CLK_CON_MUX_MUX_CLKCMU_G2D_G2D                  0x105c
#define CLK_CON_MUX_MUX_CLKCMU_G2D_MSCL                 0x1060
#define CLK_CON_MUX_MUX_CLKCMU_G3AA_G3AA                0x1064
#define CLK_CON_MUX_MUX_CLKCMU_G3D_GLB                  0x1068
#define CLK_CON_MUX_MUX_CLKCMU_G3D_NOCD                 0x106c
#define CLK_CON_MUX_MUX_CLKCMU_G3D_SWITCH               0x1070
#define CLK_CON_MUX_MUX_CLKCMU_GDC_GDC0                 0x1074
#define CLK_CON_MUX_MUX_CLKCMU_GDC_GDC1                 0x1078
#define CLK_CON_MUX_MUX_CLKCMU_GDC_SCSC                 0x107c
#define CLK_CON_MUX_MUX_CLKCMU_HPM                      0x1080
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_DPGTC               0x1084
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_NOC                 0x1088
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_USB31DRD            0x108c
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_USBDPDBG            0x1090
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_NOC                 0x1094
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_PCIE                0x1098
#define CLK_CON_MUX_MUX_CLKCMU_HSI2_MMC_CARD            0x109c
#define CLK_CON_MUX_MUX_CLKCMU_HSI2_NOC                 0x10a0
#define CLK_CON_MUX_MUX_CLKCMU_HSI2_PCIE                0x10a4
#define CLK_CON_MUX_MUX_CLKCMU_HSI2_UFS_EMBD            0x10a8
#define CLK_CON_MUX_MUX_CLKCMU_IPP_NOC                  0x10ac
#define CLK_CON_MUX_MUX_CLKCMU_ITP_NOC                  0x10b0
#define CLK_CON_MUX_MUX_CLKCMU_MCSC_ITSC                0x10b4
#define CLK_CON_MUX_MUX_CLKCMU_MCSC_MCSC                0x10b8
#define CLK_CON_MUX_MUX_CLKCMU_MFC_MFC                  0x10bc
#define CLK_CON_MUX_MUX_CLKCMU_MIF_NOCP                 0x10c0
#define CLK_CON_MUX_MUX_CLKCMU_MIF_SWITCH               0x10c4
#define CLK_CON_MUX_MUX_CLKCMU_MISC_NOC                 0x10c8
#define CLK_CON_MUX_MUX_CLKCMU_MISC_SSS                 0x10cc
#define CLK_CON_MUX_MUX_CLKCMU_NOCL0_NOC                0x10d0
#define CLK_CON_MUX_MUX_CLKCMU_NOCL1A_NOC               0x10d4
#define CLK_CON_MUX_MUX_CLKCMU_NOCL1B_NOC               0x10d8
#define CLK_CON_MUX_MUX_CLKCMU_NOCL2A_NOC               0x10dc
#define CLK_CON_MUX_MUX_CLKCMU_PDP_NOC                  0x10e0
#define CLK_CON_MUX_MUX_CLKCMU_PDP_VRA                  0x10e4
#define CLK_CON_MUX_MUX_CLKCMU_PERIC0_IP                0x10e8
#define CLK_CON_MUX_MUX_CLKCMU_PERIC0_NOC               0x10ec
#define CLK_CON_MUX_MUX_CLKCMU_PERIC1_IP                0x10f0
#define CLK_CON_MUX_MUX_CLKCMU_PERIC1_NOC               0x10f4
#define CLK_CON_MUX_MUX_CLKCMU_TNR_NOC                  0x10f8
#define CLK_CON_MUX_MUX_CLKCMU_TOP_BOOST_OPTION1        0x10fc
#define CLK_CON_MUX_MUX_CLKCMU_TOP_CMUREF               0x1100
#define CLK_CON_MUX_MUX_CLKCMU_TPU_NOC                  0x1104
#define CLK_CON_MUX_MUX_CLKCMU_TPU_TPU                  0x1108
#define CLK_CON_MUX_MUX_CLKCMU_TPU_TPUCTL               0x110c
#define CLK_CON_MUX_MUX_CLKCMU_TPU_UART                 0x1110
#define CLK_CON_MUX_MUX_CMU_CMUREF                      0x1114
#define CLK_CON_DIV_CLKCMU_AUR_AUR                      0x1804
#define CLK_CON_DIV_CLKCMU_AUR_AURCTL                   0x1808
#define CLK_CON_DIV_CLKCMU_AUR_NOC                      0x180c
#define CLK_CON_DIV_CLKCMU_BO_NOC                       0x1810
#define CLK_CON_DIV_CLKCMU_CIS_CLK0                     0x1814
#define CLK_CON_DIV_CLKCMU_CIS_CLK1                     0x1818
#define CLK_CON_DIV_CLKCMU_CIS_CLK2                     0x181c
#define CLK_CON_DIV_CLKCMU_CIS_CLK3                     0x1820
#define CLK_CON_DIV_CLKCMU_CIS_CLK4                     0x1824
#define CLK_CON_DIV_CLKCMU_CIS_CLK5                     0x1828
#define CLK_CON_DIV_CLKCMU_CIS_CLK6                     0x182c
#define CLK_CON_DIV_CLKCMU_CIS_CLK7                     0x1830
#define CLK_CON_DIV_CLKCMU_CPUCL0_DBG                   0x1834
#define CLK_CON_DIV_CLKCMU_CPUCL0_SWITCH                0x1838
#define CLK_CON_DIV_CLKCMU_CPUCL1_SWITCH                0x183c
#define CLK_CON_DIV_CLKCMU_CPUCL2_SWITCH                0x1840
#define CLK_CON_DIV_CLKCMU_CSIS_NOC                     0x1844
#define CLK_CON_DIV_CLKCMU_DISP_NOC                     0x1848
#define CLK_CON_DIV_CLKCMU_DNS_NOC                      0x184c
#define CLK_CON_DIV_CLKCMU_DPU_NOC                      0x1850
#define CLK_CON_DIV_CLKCMU_EH_NOC                       0x1854
#define CLK_CON_DIV_CLKCMU_G2D_G2D                      0x1858
#define CLK_CON_DIV_CLKCMU_G2D_MSCL                     0x185c
#define CLK_CON_DIV_CLKCMU_G3AA_G3AA                    0x1860
#define CLK_CON_DIV_CLKCMU_G3D_GLB                      0x1864
#define CLK_CON_DIV_CLKCMU_G3D_NOCD                     0x1868
#define CLK_CON_DIV_CLKCMU_G3D_SWITCH                   0x186c
#define CLK_CON_DIV_CLKCMU_GDC_GDC0                     0x1870
#define CLK_CON_DIV_CLKCMU_GDC_GDC1                     0x1874
#define CLK_CON_DIV_CLKCMU_GDC_SCSC                     0x1878
#define CLK_CON_DIV_CLKCMU_HPM                          0x187c
#define CLK_CON_DIV_CLKCMU_HSI0_DPGTC                   0x1880
#define CLK_CON_DIV_CLKCMU_HSI0_NOC                     0x1884
#define CLK_CON_DIV_CLKCMU_HSI0_USB31DRD                0x1888
#define CLK_CON_DIV_CLKCMU_HSI1_NOC                     0x1890
#define CLK_CON_DIV_CLKCMU_HSI1_PCIE                    0x1894
#define CLK_CON_DIV_CLKCMU_HSI2_MMC_CARD                0x1898
#define CLK_CON_DIV_CLKCMU_HSI2_NOC                     0x189c
#define CLK_CON_DIV_CLKCMU_HSI2_PCIE                    0x18a0
#define CLK_CON_DIV_CLKCMU_HSI2_UFS_EMBD                0x18a4
#define CLK_CON_DIV_CLKCMU_IPP_NOC                      0x18a8
#define CLK_CON_DIV_CLKCMU_ITP_NOC                      0x18ac
#define CLK_CON_DIV_CLKCMU_MCSC_ITSC                    0x18b0
#define CLK_CON_DIV_CLKCMU_MCSC_MCSC                    0x18b4
#define CLK_CON_DIV_CLKCMU_MFC_MFC                      0x18b8
#define CLK_CON_DIV_CLKCMU_MIF_NOCP                     0x18bc
#define CLK_CON_DIV_CLKCMU_MISC_NOC                     0x18c0
#define CLK_CON_DIV_CLKCMU_MISC_SSS                     0x18c4
#define CLK_CON_DIV_CLKCMU_NOCL0_NOC                    0x18c8
#define CLK_CON_DIV_CLKCMU_NOCL1A_NOC                   0x18cc
#define CLK_CON_DIV_CLKCMU_NOCL1B_NOC                   0x18d0
#define CLK_CON_DIV_CLKCMU_NOCL2A_NOC                   0x18d4
#define CLK_CON_DIV_CLKCMU_PDP_NOC                      0x18dc
#define CLK_CON_DIV_CLKCMU_PDP_VRA                      0x18e0
#define CLK_CON_DIV_CLKCMU_PERIC0_IP                    0x18e4
#define CLK_CON_DIV_CLKCMU_PERIC0_NOC                   0x18e8
#define CLK_CON_DIV_CLKCMU_PERIC1_IP                    0x18ec
#define CLK_CON_DIV_CLKCMU_PERIC1_NOC                   0x18f0
#define CLK_CON_DIV_CLKCMU_TNR_NOC                      0x18f4
#define CLK_CON_DIV_CLKCMU_TPU_NOC                      0x18f8
#define CLK_CON_DIV_CLKCMU_TPU_TPU                      0x18fc
#define CLK_CON_DIV_CLKCMU_TPU_TPUCTL                   0x1900
#define CLK_CON_DIV_CLKCMU_TPU_UART                     0x1904
#define CLK_CON_DIV_DIV_CLKCMU_CMU_BOOST                0x1920
#define CLK_CON_DIV_DIV_CLK_CMU_CMUREF                  0x1924
#define CLK_CON_DIV_PLL_SHARED0_DIV2                    0x1928
#define CLK_CON_DIV_PLL_SHARED0_DIV3                    0x192c
#define CLK_CON_DIV_PLL_SHARED0_DIV4                    0x1930
#define CLK_CON_DIV_PLL_SHARED0_DIV5                    0x1934
#define CLK_CON_DIV_PLL_SHARED1_DIV2                    0x1938
#define CLK_CON_DIV_PLL_SHARED1_DIV3                    0x193c
#define CLK_CON_DIV_PLL_SHARED1_DIV4                    0x1940
#define CLK_CON_DIV_PLL_SHARED2_DIV2                    0x1944
#define CLK_CON_DIV_PLL_SHARED3_DIV2                    0x1948
#define CLK_CON_GAT_CLKCMU_CPUCL0_BOOST                 0x2000
#define CLK_CON_GAT_CLKCMU_CPUCL1_BOOST                 0x2004
#define CLK_CON_GAT_CLKCMU_CPUCL2_BOOST                 0x2008
#define CLK_CON_GAT_CLKCMU_MIF_BOOST                    0x200c
#define CLK_CON_GAT_CLKCMU_MIF_SWITCH                   0x2010
#define CLK_CON_GAT_CLKCMU_NOCL0_BOOST                  0x2014
#define CLK_CON_GAT_CLKCMU_NOCL1A_BOOST                 0x2018
#define CLK_CON_GAT_CLKCMU_NOCL1B_BOOST                 0x201c
#define CLK_CON_GAT_CLKCMU_NOCL2A_BOOST                 0x2020
#define CLK_CON_GAT_GATE_CLKCMU_AUR_AUR                 0x2028
#define CLK_CON_GAT_GATE_CLKCMU_AUR_AURCTL              0x202c
#define CLK_CON_GAT_GATE_CLKCMU_AUR_NOC                 0x2030
#define CLK_CON_GAT_GATE_CLKCMU_BO_NOC                  0x2034
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK0                0x2038
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK1                0x203c
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK2                0x2040
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK3                0x2044
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK4                0x2048
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK5                0x204c
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK6                0x2050
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK7                0x2054
#define CLK_CON_GAT_GATE_CLKCMU_CMU_BOOST               0x2058
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL0_DBG_NOC          0x205c
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL0_SWITCH           0x2060
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL1_SWITCH           0x2064
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL2_SWITCH           0x2068
#define CLK_CON_GAT_GATE_CLKCMU_CSIS_NOC                0x206c
#define CLK_CON_GAT_GATE_CLKCMU_DISP_NOC                0x2070
#define CLK_CON_GAT_GATE_CLKCMU_DNS_NOC                 0x2074
#define CLK_CON_GAT_GATE_CLKCMU_DPU_NOC                 0x2078
#define CLK_CON_GAT_GATE_CLKCMU_EH_NOC                  0x207c
#define CLK_CON_GAT_GATE_CLKCMU_G2D_G2D                 0x2080
#define CLK_CON_GAT_GATE_CLKCMU_G2D_MSCL                0x2084
#define CLK_CON_GAT_GATE_CLKCMU_G3AA_G3AA               0x2088
#define CLK_CON_GAT_GATE_CLKCMU_G3D_GLB                 0x208c
#define CLK_CON_GAT_GATE_CLKCMU_G3D_NOCD                0x2090
#define CLK_CON_GAT_GATE_CLKCMU_G3D_SWITCH              0x2094
#define CLK_CON_GAT_GATE_CLKCMU_GDC_GDC0                0x2098
#define CLK_CON_GAT_GATE_CLKCMU_GDC_GDC1                0x209c
#define CLK_CON_GAT_GATE_CLKCMU_GDC_SCSC                0x20a0
#define CLK_CON_GAT_GATE_CLKCMU_HPM                     0x20a4
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_DPGTC              0x20a8
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_NOC                0x20ac
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_USB31DRD           0x20b0
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_USBDPDBG           0x20b4
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_NOC                0x20b8
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_PCIE               0x20bc
#define CLK_CON_GAT_GATE_CLKCMU_HSI2_MMCCARD            0x20c0
#define CLK_CON_GAT_GATE_CLKCMU_HSI2_NOC                0x20c4
#define CLK_CON_GAT_GATE_CLKCMU_HSI2_PCIE               0x20c8
#define CLK_CON_GAT_GATE_CLKCMU_HSI2_UFS_EMBD           0x20cc
#define CLK_CON_GAT_GATE_CLKCMU_IPP_NOC                 0x20d0
#define CLK_CON_GAT_GATE_CLKCMU_ITP_NOC                 0x20d4
#define CLK_CON_GAT_GATE_CLKCMU_MCSC_ITSC               0x20d8
#define CLK_CON_GAT_GATE_CLKCMU_MCSC_MCSC               0x20dc
#define CLK_CON_GAT_GATE_CLKCMU_MFC_MFC                 0x20e0
#define CLK_CON_GAT_GATE_CLKCMU_MIF_NOCP                0x20e4
#define CLK_CON_GAT_GATE_CLKCMU_MISC_NOC                0x20e8
#define CLK_CON_GAT_GATE_CLKCMU_MISC_SSS                0x20ec
#define CLK_CON_GAT_GATE_CLKCMU_NOCL0_NOC               0x20f0
#define CLK_CON_GAT_GATE_CLKCMU_NOCL1A_NOC              0x20f4
#define CLK_CON_GAT_GATE_CLKCMU_NOCL1B_NOC              0x20f8
#define CLK_CON_GAT_GATE_CLKCMU_NOCL2A_NOC              0x20fc
#define CLK_CON_GAT_GATE_CLKCMU_PDP_NOC                 0x2100
#define CLK_CON_GAT_GATE_CLKCMU_PDP_VRA                 0x2104
#define CLK_CON_GAT_GATE_CLKCMU_PERIC0_IP               0x2108
#define CLK_CON_GAT_GATE_CLKCMU_PERIC0_NOC              0x210c
#define CLK_CON_GAT_GATE_CLKCMU_PERIC1_IP               0x2110
#define CLK_CON_GAT_GATE_CLKCMU_PERIC1_NOC              0x2114
#define CLK_CON_GAT_GATE_CLKCMU_TNR_NOC                 0x2118
#define CLK_CON_GAT_GATE_CLKCMU_TOP_CMUREF              0x211c
#define CLK_CON_GAT_GATE_CLKCMU_TPU_NOC                 0x2120
#define CLK_CON_GAT_GATE_CLKCMU_TPU_TPU                 0x2124
#define CLK_CON_GAT_GATE_CLKCMU_TPU_TPUCTL              0x2128
#define CLK_CON_GAT_GATE_CLKCMU_TPU_UART                0x212c

static const struct samsung_pll_clock top_pll_clks[] __initconst = {
	PLL(pll_0517x, CLK_FOUT_SHARED0_PLL, "fout_shared0_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED0, PLL_CON3_PLL_SHARED0,
	    NULL),
	PLL(pll_0517x, CLK_FOUT_SHARED1_PLL, "fout_shared1_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED1, PLL_CON3_PLL_SHARED1,
	    NULL),
	PLL(pll_0518x, CLK_FOUT_SHARED2_PLL, "fout_shared2_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED2, PLL_CON3_PLL_SHARED2,
	    NULL),
	PLL(pll_0518x, CLK_FOUT_SHARED3_PLL, "fout_shared3_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED3, PLL_CON3_PLL_SHARED3,
	    NULL),
	PLL(pll_0518x, CLK_FOUT_SPARE_PLL, "fout_spare_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SPARE, PLL_CON3_PLL_SPARE,
	    NULL),
	PLL(pll_0517x, CLK_FOUT_LF_MIF_PLL, "fout_lf_mif_pll", "oscclk",
	    PLL_LOCKTIME_PLL_LF_MIF, PLL_CON3_PLL_LF_MIF,
	    NULL),
};

static const unsigned long top_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_LF_MIF,
	PLL_LOCKTIME_PLL_SHARED0,
	PLL_LOCKTIME_PLL_SHARED1,
	PLL_LOCKTIME_PLL_SHARED2,
	PLL_LOCKTIME_PLL_SHARED3,
	PLL_LOCKTIME_PLL_SPARE,
	PLL_CON0_PLL_LF_MIF,
	PLL_CON3_PLL_LF_MIF,
	PLL_CON0_PLL_SHARED0,
	PLL_CON3_PLL_SHARED0,
	PLL_CON0_PLL_SHARED1,
	PLL_CON3_PLL_SHARED1,
	PLL_CON0_PLL_SHARED2,
	PLL_CON3_PLL_SHARED2,
	PLL_CON0_PLL_SHARED3,
	PLL_CON3_PLL_SHARED3,
	PLL_CON0_PLL_SPARE,
	PLL_CON3_PLL_SPARE,
	CLK_CON_MUX_MUX_CLKCMU_AUR_AUR,
	CLK_CON_MUX_MUX_CLKCMU_AUR_AURCTL,
	CLK_CON_MUX_MUX_CLKCMU_AUR_NOC,
	CLK_CON_MUX_MUX_CLKCMU_BO_NOC,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK0,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK1,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK2,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK3,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK4,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK5,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK6,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK7,
	CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST,
	CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST_OPTION1,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL0_DBG,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL0_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL1_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL2_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_CSIS_NOC,
	CLK_CON_MUX_MUX_CLKCMU_DISP_NOC,
	CLK_CON_MUX_MUX_CLKCMU_DNS_NOC,
	CLK_CON_MUX_MUX_CLKCMU_DPU_NOC,
	CLK_CON_MUX_MUX_CLKCMU_EH_NOC,
	CLK_CON_MUX_MUX_CLKCMU_G2D_G2D,
	CLK_CON_MUX_MUX_CLKCMU_G2D_MSCL,
	CLK_CON_MUX_MUX_CLKCMU_G3AA_G3AA,
	CLK_CON_MUX_MUX_CLKCMU_G3D_GLB,
	CLK_CON_MUX_MUX_CLKCMU_G3D_NOCD,
	CLK_CON_MUX_MUX_CLKCMU_G3D_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_GDC_GDC0,
	CLK_CON_MUX_MUX_CLKCMU_GDC_GDC1,
	CLK_CON_MUX_MUX_CLKCMU_GDC_SCSC,
	CLK_CON_MUX_MUX_CLKCMU_HPM,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_DPGTC,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_NOC,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_USB31DRD,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_USBDPDBG,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_NOC,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_PCIE,
	CLK_CON_MUX_MUX_CLKCMU_HSI2_MMC_CARD,
	CLK_CON_MUX_MUX_CLKCMU_HSI2_NOC,
	CLK_CON_MUX_MUX_CLKCMU_HSI2_PCIE,
	CLK_CON_MUX_MUX_CLKCMU_HSI2_UFS_EMBD,
	CLK_CON_MUX_MUX_CLKCMU_IPP_NOC,
	CLK_CON_MUX_MUX_CLKCMU_ITP_NOC,
	CLK_CON_MUX_MUX_CLKCMU_MCSC_ITSC,
	CLK_CON_MUX_MUX_CLKCMU_MCSC_MCSC,
	CLK_CON_MUX_MUX_CLKCMU_MFC_MFC,
	CLK_CON_MUX_MUX_CLKCMU_MIF_NOCP,
	CLK_CON_MUX_MUX_CLKCMU_MIF_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_MISC_NOC,
	CLK_CON_MUX_MUX_CLKCMU_MISC_SSS,
	CLK_CON_MUX_MUX_CLKCMU_NOCL0_NOC,
	CLK_CON_MUX_MUX_CLKCMU_NOCL1A_NOC,
	CLK_CON_MUX_MUX_CLKCMU_NOCL1B_NOC,
	CLK_CON_MUX_MUX_CLKCMU_NOCL2A_NOC,
	CLK_CON_MUX_MUX_CLKCMU_PDP_NOC,
	CLK_CON_MUX_MUX_CLKCMU_PDP_VRA,
	CLK_CON_MUX_MUX_CLKCMU_PERIC0_IP,
	CLK_CON_MUX_MUX_CLKCMU_PERIC0_NOC,
	CLK_CON_MUX_MUX_CLKCMU_PERIC1_IP,
	CLK_CON_MUX_MUX_CLKCMU_PERIC1_NOC,
	CLK_CON_MUX_MUX_CLKCMU_TNR_NOC,
	CLK_CON_MUX_MUX_CLKCMU_TOP_BOOST_OPTION1,
	CLK_CON_MUX_MUX_CLKCMU_TOP_CMUREF,
	CLK_CON_MUX_MUX_CLKCMU_TPU_NOC,
	CLK_CON_MUX_MUX_CLKCMU_TPU_TPU,
	CLK_CON_MUX_MUX_CLKCMU_TPU_TPUCTL,
	CLK_CON_MUX_MUX_CLKCMU_TPU_UART,
	CLK_CON_MUX_MUX_CMU_CMUREF,
	CLK_CON_DIV_CLKCMU_AUR_AUR,
	CLK_CON_DIV_CLKCMU_AUR_AURCTL,
	CLK_CON_DIV_CLKCMU_AUR_NOC,
	CLK_CON_DIV_CLKCMU_BO_NOC,
	CLK_CON_DIV_CLKCMU_CIS_CLK0,
	CLK_CON_DIV_CLKCMU_CIS_CLK1,
	CLK_CON_DIV_CLKCMU_CIS_CLK2,
	CLK_CON_DIV_CLKCMU_CIS_CLK3,
	CLK_CON_DIV_CLKCMU_CIS_CLK4,
	CLK_CON_DIV_CLKCMU_CIS_CLK5,
	CLK_CON_DIV_CLKCMU_CIS_CLK6,
	CLK_CON_DIV_CLKCMU_CIS_CLK7,
	CLK_CON_DIV_CLKCMU_CPUCL0_DBG,
	CLK_CON_DIV_CLKCMU_CPUCL0_SWITCH,
	CLK_CON_DIV_CLKCMU_CPUCL1_SWITCH,
	CLK_CON_DIV_CLKCMU_CPUCL2_SWITCH,
	CLK_CON_DIV_CLKCMU_CSIS_NOC,
	CLK_CON_DIV_CLKCMU_DISP_NOC,
	CLK_CON_DIV_CLKCMU_DNS_NOC,
	CLK_CON_DIV_CLKCMU_DPU_NOC,
	CLK_CON_DIV_CLKCMU_EH_NOC,
	CLK_CON_DIV_CLKCMU_G2D_G2D,
	CLK_CON_DIV_CLKCMU_G2D_MSCL,
	CLK_CON_DIV_CLKCMU_G3AA_G3AA,
	CLK_CON_DIV_CLKCMU_G3D_GLB,
	CLK_CON_DIV_CLKCMU_G3D_NOCD,
	CLK_CON_DIV_CLKCMU_G3D_SWITCH,
	CLK_CON_DIV_CLKCMU_GDC_GDC0,
	CLK_CON_DIV_CLKCMU_GDC_GDC1,
	CLK_CON_DIV_CLKCMU_GDC_SCSC,
	CLK_CON_DIV_CLKCMU_HPM,
	CLK_CON_DIV_CLKCMU_HSI0_DPGTC,
	CLK_CON_DIV_CLKCMU_HSI0_NOC,
	CLK_CON_DIV_CLKCMU_HSI0_USB31DRD,
	CLK_CON_DIV_CLKCMU_HSI1_NOC,
	CLK_CON_DIV_CLKCMU_HSI1_PCIE,
	CLK_CON_DIV_CLKCMU_HSI2_MMC_CARD,
	CLK_CON_DIV_CLKCMU_HSI2_NOC,
	CLK_CON_DIV_CLKCMU_HSI2_PCIE,
	CLK_CON_DIV_CLKCMU_HSI2_UFS_EMBD,
	CLK_CON_DIV_CLKCMU_IPP_NOC,
	CLK_CON_DIV_CLKCMU_ITP_NOC,
	CLK_CON_DIV_CLKCMU_MCSC_ITSC,
	CLK_CON_DIV_CLKCMU_MCSC_MCSC,
	CLK_CON_DIV_CLKCMU_MFC_MFC,
	CLK_CON_DIV_CLKCMU_MIF_NOCP,
	CLK_CON_DIV_CLKCMU_MISC_NOC,
	CLK_CON_DIV_CLKCMU_MISC_SSS,
	CLK_CON_DIV_CLKCMU_NOCL0_NOC,
	CLK_CON_DIV_CLKCMU_NOCL1A_NOC,
	CLK_CON_DIV_CLKCMU_NOCL1B_NOC,
	CLK_CON_DIV_CLKCMU_NOCL2A_NOC,
	CLK_CON_DIV_CLKCMU_PDP_NOC,
	CLK_CON_DIV_CLKCMU_PDP_VRA,
	CLK_CON_DIV_CLKCMU_PERIC0_IP,
	CLK_CON_DIV_CLKCMU_PERIC0_NOC,
	CLK_CON_DIV_CLKCMU_PERIC1_IP,
	CLK_CON_DIV_CLKCMU_PERIC1_NOC,
	CLK_CON_DIV_CLKCMU_TNR_NOC,
	CLK_CON_DIV_CLKCMU_TPU_NOC,
	CLK_CON_DIV_CLKCMU_TPU_TPU,
	CLK_CON_DIV_CLKCMU_TPU_TPUCTL,
	CLK_CON_DIV_CLKCMU_TPU_UART,
	CLK_CON_DIV_DIV_CLKCMU_CMU_BOOST,
	CLK_CON_DIV_DIV_CLK_CMU_CMUREF,
	CLK_CON_DIV_PLL_SHARED0_DIV2,
	CLK_CON_DIV_PLL_SHARED0_DIV3,
	CLK_CON_DIV_PLL_SHARED0_DIV4,
	CLK_CON_DIV_PLL_SHARED0_DIV5,
	CLK_CON_DIV_PLL_SHARED1_DIV2,
	CLK_CON_DIV_PLL_SHARED1_DIV3,
	CLK_CON_DIV_PLL_SHARED1_DIV4,
	CLK_CON_DIV_PLL_SHARED2_DIV2,
	CLK_CON_DIV_PLL_SHARED3_DIV2,
	CLK_CON_GAT_CLKCMU_CPUCL0_BOOST,
	CLK_CON_GAT_CLKCMU_CPUCL1_BOOST,
	CLK_CON_GAT_CLKCMU_CPUCL2_BOOST,
	CLK_CON_GAT_CLKCMU_MIF_BOOST,
	CLK_CON_GAT_CLKCMU_MIF_SWITCH,
	CLK_CON_GAT_CLKCMU_NOCL0_BOOST,
	CLK_CON_GAT_CLKCMU_NOCL1A_BOOST,
	CLK_CON_GAT_CLKCMU_NOCL1B_BOOST,
	CLK_CON_GAT_CLKCMU_NOCL2A_BOOST,
	CLK_CON_GAT_GATE_CLKCMU_AUR_AUR,
	CLK_CON_GAT_GATE_CLKCMU_AUR_AURCTL,
	CLK_CON_GAT_GATE_CLKCMU_AUR_NOC,
	CLK_CON_GAT_GATE_CLKCMU_BO_NOC,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK0,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK1,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK2,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK3,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK4,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK5,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK6,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK7,
	CLK_CON_GAT_GATE_CLKCMU_CMU_BOOST,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL0_DBG_NOC,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL0_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL1_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL2_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_CSIS_NOC,
	CLK_CON_GAT_GATE_CLKCMU_DISP_NOC,
	CLK_CON_GAT_GATE_CLKCMU_DNS_NOC,
	CLK_CON_GAT_GATE_CLKCMU_DPU_NOC,
	CLK_CON_GAT_GATE_CLKCMU_EH_NOC,
	CLK_CON_GAT_GATE_CLKCMU_G2D_G2D,
	CLK_CON_GAT_GATE_CLKCMU_G2D_MSCL,
	CLK_CON_GAT_GATE_CLKCMU_G3AA_G3AA,
	CLK_CON_GAT_GATE_CLKCMU_G3D_GLB,
	CLK_CON_GAT_GATE_CLKCMU_G3D_NOCD,
	CLK_CON_GAT_GATE_CLKCMU_G3D_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_GDC_GDC0,
	CLK_CON_GAT_GATE_CLKCMU_GDC_GDC1,
	CLK_CON_GAT_GATE_CLKCMU_GDC_SCSC,
	CLK_CON_GAT_GATE_CLKCMU_HPM,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_DPGTC,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_NOC,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_USB31DRD,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_USBDPDBG,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_NOC,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_PCIE,
	CLK_CON_GAT_GATE_CLKCMU_HSI2_MMCCARD,
	CLK_CON_GAT_GATE_CLKCMU_HSI2_NOC,
	CLK_CON_GAT_GATE_CLKCMU_HSI2_PCIE,
	CLK_CON_GAT_GATE_CLKCMU_HSI2_UFS_EMBD,
	CLK_CON_GAT_GATE_CLKCMU_IPP_NOC,
	CLK_CON_GAT_GATE_CLKCMU_ITP_NOC,
	CLK_CON_GAT_GATE_CLKCMU_MCSC_ITSC,
	CLK_CON_GAT_GATE_CLKCMU_MCSC_MCSC,
	CLK_CON_GAT_GATE_CLKCMU_MFC_MFC,
	CLK_CON_GAT_GATE_CLKCMU_MIF_NOCP,
	CLK_CON_GAT_GATE_CLKCMU_MISC_NOC,
	CLK_CON_GAT_GATE_CLKCMU_MISC_SSS,
	CLK_CON_GAT_GATE_CLKCMU_NOCL0_NOC,
	CLK_CON_GAT_GATE_CLKCMU_NOCL1A_NOC,
	CLK_CON_GAT_GATE_CLKCMU_NOCL1B_NOC,
	CLK_CON_GAT_GATE_CLKCMU_NOCL2A_NOC,
	CLK_CON_GAT_GATE_CLKCMU_PDP_NOC,
	CLK_CON_GAT_GATE_CLKCMU_PDP_VRA,
	CLK_CON_GAT_GATE_CLKCMU_PERIC0_IP,
	CLK_CON_GAT_GATE_CLKCMU_PERIC0_NOC,
	CLK_CON_GAT_GATE_CLKCMU_PERIC1_IP,
	CLK_CON_GAT_GATE_CLKCMU_PERIC1_NOC,
	CLK_CON_GAT_GATE_CLKCMU_TNR_NOC,
	CLK_CON_GAT_GATE_CLKCMU_TOP_CMUREF,
	CLK_CON_GAT_GATE_CLKCMU_TPU_NOC,
	CLK_CON_GAT_GATE_CLKCMU_TPU_TPU,
	CLK_CON_GAT_GATE_CLKCMU_TPU_TPUCTL,
	CLK_CON_GAT_GATE_CLKCMU_TPU_UART,
};

/* List of parent clocks for Muxes in CMU_TOP */
PNAME(mout_pll_shared0_p) = { "oscclk", "fout_shared0_pll" };
PNAME(mout_pll_shared1_p) = { "oscclk", "fout_shared1_pll" };
PNAME(mout_pll_shared2_p) = { "oscclk", "fout_shared2_pll" };
PNAME(mout_pll_shared3_p) = { "oscclk", "fout_shared3_pll" };
PNAME(mout_pll_spare_p) = { "oscclk", "fout_spare_pll" };
PNAME(mout_pll_lf_mif_p) = { "oscclk", "fout_lf_mif_pll" };
PNAME(mout_clkcmu_mfc_mfc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_hsi0_usb31drd_p) = { "oscclk", "pll_shared2_div2" };
PNAME(mout_clkcmu_g2d_g2d_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_csis_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_cpucl0_switch_p) = { "fout_shared1_pll", "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "fout_spare_pll" };
PNAME(mout_clkcmu_nocl0_noc_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div5", "fout_spare_pll" };
PNAME(mout_clkcmu_mif_switch_p) = { "fout_shared0_pll", "fout_shared1_pll", "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "pll_shared0_div3", "fout_lf_mif_pll", "fout_spare_pll" };
PNAME(mout_clkcmu_itp_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_g3aa_g3aa_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_mcsc_itsc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_g2d_mscl_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk", "oscclk" };
PNAME(mout_clkcmu_hpm_p) = { "oscclk", "pll_shared1_div3", "pll_shared0_div4", "pll_shared2_div2" };
PNAME(mout_clkcmu_cpucl0_dbg_p) = { "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_hsi1_noc_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cis_clk0_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cis_clk1_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cis_clk2_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cis_clk3_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_bo_noc_p) = { "fout_shared2_pll", "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_hsi2_ufs_embd_p) = { "oscclk", "pll_shared0_div4", "pll_shared2_div2", "fout_spare_pll" };
PNAME(mout_cmu_cmuref_p) = { "mout_clkcmu_top_boost_option1", "dout_clk_cmu_cmuref" };
PNAME(mout_clkcmu_peric0_noc_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_peric1_noc_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_misc_noc_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_hsi0_dpgtc_p) = { "oscclk", "pll_shared0_div4", "pll_shared2_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_hsi2_pcie_p) = { "oscclk", "pll_shared2_div2" };
PNAME(mout_clkcmu_hsi2_noc_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk", "oscclk" };
PNAME(mout_clkcmu_mif_nocp_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared0_div5", "fout_spare_pll" };
PNAME(mout_clkcmu_peric0_ip_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_peric1_ip_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_tpu_noc_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_hsi0_usbdpdbg_p) = { "oscclk", "pll_shared2_div2" };
PNAME(mout_clkcmu_pdp_vra_p) = { "fout_shared2_pll", "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_dpu_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_cpucl1_switch_p) = { "fout_shared1_pll", "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "fout_spare_pll" };
PNAME(mout_clkcmu_hsi1_pcie_p) = { "oscclk", "pll_shared2_div2" };
PNAME(mout_clkcmu_hsi0_noc_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk", "oscclk" };
PNAME(mout_clkcmu_top_cmuref_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2" };
PNAME(mout_clkcmu_ipp_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_cis_clk4_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cmu_boost_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2" };
PNAME(mout_clkcmu_tnr_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_nocl2a_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_nocl1a_noc_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div5", "fout_spare_pll" };
PNAME(mout_clkcmu_nocl1b_noc_p) = { "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cis_clk5_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_cis_clk6_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_dns_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_gdc_gdc0_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_gdc_gdc1_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_mcsc_mcsc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_tpu_tpu_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_hsi2_mmc_card_p) = { "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_cis_clk7_p) = { "oscclk", "pll_shared0_div3", "pll_shared1_div3", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll", "oscclk", "oscclk" };
PNAME(mout_clkcmu_g3d_glb_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_cpucl2_switch_p) = { "fout_shared1_pll", "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "fout_spare_pll" };
PNAME(mout_clkcmu_gdc_scsc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_misc_sss_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_disp_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_eh_noc_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div5", "fout_spare_pll" };
PNAME(mout_clkcmu_cmu_boost_option1_p) = { "dout_clkcmu_cmu_boost", "clk_cmu_boost_option1" };
PNAME(mout_clkcmu_top_boost_option1_p) = { "oscclk", "clk_cmu_boost_option1" };
PNAME(mout_clkcmu_pdp_noc_p) = { "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll", "oscclk" };
PNAME(mout_clkcmu_tpu_uart_p) = { "pll_shared0_div4", "pll_shared2_div2", "pll_shared3_div2", "fout_spare_pll" };
PNAME(mout_clkcmu_tpu_tpuctl_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_g3d_switch_p) = { "fout_shared2_pll", "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "fout_spare_pll", "fout_spare_pll" };
PNAME(mout_clkcmu_g3d_nocd_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_aur_aur_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div4", "fout_spare_pll" };
PNAME(mout_clkcmu_aur_noc_p) = { "pll_shared0_div2", "pll_shared1_div2", "fout_shared2_pll", "fout_shared3_pll", "pll_shared0_div3", "pll_shared1_div3", "pll_shared0_div5", "fout_spare_pll" };
PNAME(mout_clkcmu_aur_aurctl_p) = { "fout_shared2_pll", "pll_shared0_div3", "fout_shared3_pll", "pll_shared1_div3", "pll_shared0_div4", "pll_shared1_div4", "pll_shared2_div2", "fout_spare_pll" };

static const struct samsung_mux_clock top_mux_clks[] __initconst = {
	MUX(CLK_MOUT_PLL_SHARED0, "mout_pll_shared0", mout_pll_shared0_p,
	    PLL_CON0_PLL_SHARED0, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED1, "mout_pll_shared1", mout_pll_shared1_p,
	    PLL_CON0_PLL_SHARED1, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED2, "mout_pll_shared2", mout_pll_shared2_p,
	    PLL_CON0_PLL_SHARED2, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED3, "mout_pll_shared3", mout_pll_shared3_p,
	    PLL_CON0_PLL_SHARED3, 4, 1),
	MUX(CLK_MOUT_PLL_SPARE, "mout_pll_spare", mout_pll_spare_p,
	    PLL_CON0_PLL_SPARE, 4, 1),
	MUX(CLK_MOUT_PLL_LF_MIF, "mout_pll_lf_mif", mout_pll_lf_mif_p,
	    PLL_CON0_PLL_LF_MIF, 4, 1),
	MUX(CLK_MOUT_CLKCMU_MFC_MFC, "mout_clkcmu_mfc_mfc", mout_clkcmu_mfc_mfc_p,
	    CLK_CON_MUX_MUX_CLKCMU_MFC_MFC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HSI0_USB31DRD, "mout_clkcmu_hsi0_usb31drd", mout_clkcmu_hsi0_usb31drd_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI0_USB31DRD, 0, 1),
	MUX(CLK_MOUT_CLKCMU_G2D_G2D, "mout_clkcmu_g2d_g2d", mout_clkcmu_g2d_g2d_p,
	    CLK_CON_MUX_MUX_CLKCMU_G2D_G2D, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CSIS_NOC, "mout_clkcmu_csis_noc", mout_clkcmu_csis_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_CSIS_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CPUCL0_SWITCH, "mout_clkcmu_cpucl0_switch", mout_clkcmu_cpucl0_switch_p,
	    CLK_CON_MUX_MUX_CLKCMU_CPUCL0_SWITCH, 0, 3),
	MUX(CLK_MOUT_CLKCMU_NOCL0_NOC, "mout_clkcmu_nocl0_noc", mout_clkcmu_nocl0_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_NOCL0_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_MIF_SWITCH, "mout_clkcmu_mif_switch", mout_clkcmu_mif_switch_p,
	    CLK_CON_MUX_MUX_CLKCMU_MIF_SWITCH, 0, 3),
	MUX(CLK_MOUT_CLKCMU_ITP_NOC, "mout_clkcmu_itp_noc", mout_clkcmu_itp_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_ITP_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_G3AA_G3AA, "mout_clkcmu_g3aa_g3aa", mout_clkcmu_g3aa_g3aa_p,
	    CLK_CON_MUX_MUX_CLKCMU_G3AA_G3AA, 0, 3),
	MUX(CLK_MOUT_CLKCMU_MCSC_ITSC, "mout_clkcmu_mcsc_itsc", mout_clkcmu_mcsc_itsc_p,
	    CLK_CON_MUX_MUX_CLKCMU_MCSC_ITSC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_G2D_MSCL, "mout_clkcmu_g2d_mscl", mout_clkcmu_g2d_mscl_p,
	    CLK_CON_MUX_MUX_CLKCMU_G2D_MSCL, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HPM, "mout_clkcmu_hpm", mout_clkcmu_hpm_p,
	    CLK_CON_MUX_MUX_CLKCMU_HPM, 0, 2),
	MUX(CLK_MOUT_CLKCMU_CPUCL0_DBG, "mout_clkcmu_cpucl0_dbg", mout_clkcmu_cpucl0_dbg_p,
	    CLK_CON_MUX_MUX_CLKCMU_CPUCL0_DBG, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HSI1_NOC, "mout_clkcmu_hsi1_noc", mout_clkcmu_hsi1_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI1_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK0, "mout_clkcmu_cis_clk0", mout_clkcmu_cis_clk0_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK0, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK1, "mout_clkcmu_cis_clk1", mout_clkcmu_cis_clk1_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK1, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK2, "mout_clkcmu_cis_clk2", mout_clkcmu_cis_clk2_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK2, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK3, "mout_clkcmu_cis_clk3", mout_clkcmu_cis_clk3_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK3, 0, 3),
	MUX(CLK_MOUT_CLKCMU_BO_NOC, "mout_clkcmu_bo_noc", mout_clkcmu_bo_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_BO_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HSI2_UFS_EMBD, "mout_clkcmu_hsi2_ufs_embd", mout_clkcmu_hsi2_ufs_embd_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI2_UFS_EMBD, 0, 2),
	MUX(CLK_MOUT_CMU_CMUREF, "mout_cmu_cmuref", mout_cmu_cmuref_p,
	    CLK_CON_MUX_MUX_CMU_CMUREF, 0, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_NOC, "mout_clkcmu_peric0_noc", mout_clkcmu_peric0_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_PERIC0_NOC, 0, 2),
	MUX(CLK_MOUT_CLKCMU_PERIC1_NOC, "mout_clkcmu_peric1_noc", mout_clkcmu_peric1_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_PERIC1_NOC, 0, 2),
	MUX(CLK_MOUT_CLKCMU_MISC_NOC, "mout_clkcmu_misc_noc", mout_clkcmu_misc_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_MISC_NOC, 0, 2),
	MUX(CLK_MOUT_CLKCMU_HSI0_DPGTC, "mout_clkcmu_hsi0_dpgtc", mout_clkcmu_hsi0_dpgtc_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI0_DPGTC, 0, 2),
	MUX(CLK_MOUT_CLKCMU_HSI2_PCIE, "mout_clkcmu_hsi2_pcie", mout_clkcmu_hsi2_pcie_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI2_PCIE, 0, 1),
	MUX(CLK_MOUT_CLKCMU_HSI2_NOC, "mout_clkcmu_hsi2_noc", mout_clkcmu_hsi2_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI2_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_MIF_NOCP, "mout_clkcmu_mif_nocp", mout_clkcmu_mif_nocp_p,
	    CLK_CON_MUX_MUX_CLKCMU_MIF_NOCP, 0, 2),
	MUX(CLK_MOUT_CLKCMU_PERIC0_IP, "mout_clkcmu_peric0_ip", mout_clkcmu_peric0_ip_p,
	    CLK_CON_MUX_MUX_CLKCMU_PERIC0_IP, 0, 2),
	MUX(CLK_MOUT_CLKCMU_PERIC1_IP, "mout_clkcmu_peric1_ip", mout_clkcmu_peric1_ip_p,
	    CLK_CON_MUX_MUX_CLKCMU_PERIC1_IP, 0, 2),
	MUX(CLK_MOUT_CLKCMU_TPU_NOC, "mout_clkcmu_tpu_noc", mout_clkcmu_tpu_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_TPU_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HSI0_USBDPDBG, "mout_clkcmu_hsi0_usbdpdbg", mout_clkcmu_hsi0_usbdpdbg_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI0_USBDPDBG, 0, 1),
	MUX(CLK_MOUT_CLKCMU_PDP_VRA, "mout_clkcmu_pdp_vra", mout_clkcmu_pdp_vra_p,
	    CLK_CON_MUX_MUX_CLKCMU_PDP_VRA, 0, 3),
	MUX(CLK_MOUT_CLKCMU_DPU_NOC, "mout_clkcmu_dpu_noc", mout_clkcmu_dpu_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_DPU_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CPUCL1_SWITCH, "mout_clkcmu_cpucl1_switch", mout_clkcmu_cpucl1_switch_p,
	    CLK_CON_MUX_MUX_CLKCMU_CPUCL1_SWITCH, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HSI1_PCIE, "mout_clkcmu_hsi1_pcie", mout_clkcmu_hsi1_pcie_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI1_PCIE, 0, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_NOC, "mout_clkcmu_hsi0_noc", mout_clkcmu_hsi0_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI0_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_TOP_CMUREF, "mout_clkcmu_top_cmuref", mout_clkcmu_top_cmuref_p,
	    CLK_CON_MUX_MUX_CLKCMU_TOP_CMUREF, 0, 2),
	MUX(CLK_MOUT_CLKCMU_IPP_NOC, "mout_clkcmu_ipp_noc", mout_clkcmu_ipp_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_IPP_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK4, "mout_clkcmu_cis_clk4", mout_clkcmu_cis_clk4_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK4, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CMU_BOOST, "mout_clkcmu_cmu_boost", mout_clkcmu_cmu_boost_p,
	    CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST, 0, 2),
	MUX(CLK_MOUT_CLKCMU_TNR_NOC, "mout_clkcmu_tnr_noc", mout_clkcmu_tnr_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_TNR_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_NOCL2A_NOC, "mout_clkcmu_nocl2a_noc", mout_clkcmu_nocl2a_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_NOCL2A_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_NOCL1A_NOC, "mout_clkcmu_nocl1a_noc", mout_clkcmu_nocl1a_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_NOCL1A_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_NOCL1B_NOC, "mout_clkcmu_nocl1b_noc", mout_clkcmu_nocl1b_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_NOCL1B_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK5, "mout_clkcmu_cis_clk5", mout_clkcmu_cis_clk5_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK5, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK6, "mout_clkcmu_cis_clk6", mout_clkcmu_cis_clk6_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK6, 0, 3),
	MUX(CLK_MOUT_CLKCMU_DNS_NOC, "mout_clkcmu_dns_noc", mout_clkcmu_dns_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_DNS_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_GDC_GDC0, "mout_clkcmu_gdc_gdc0", mout_clkcmu_gdc_gdc0_p,
	    CLK_CON_MUX_MUX_CLKCMU_GDC_GDC0, 0, 3),
	MUX(CLK_MOUT_CLKCMU_GDC_GDC1, "mout_clkcmu_gdc_gdc1", mout_clkcmu_gdc_gdc1_p,
	    CLK_CON_MUX_MUX_CLKCMU_GDC_GDC1, 0, 3),
	MUX(CLK_MOUT_CLKCMU_MCSC_MCSC, "mout_clkcmu_mcsc_mcsc", mout_clkcmu_mcsc_mcsc_p,
	    CLK_CON_MUX_MUX_CLKCMU_MCSC_MCSC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_TPU_TPU, "mout_clkcmu_tpu_tpu", mout_clkcmu_tpu_tpu_p,
	    CLK_CON_MUX_MUX_CLKCMU_TPU_TPU, 0, 3),
	MUX(CLK_MOUT_CLKCMU_HSI2_MMC_CARD, "mout_clkcmu_hsi2_mmc_card", mout_clkcmu_hsi2_mmc_card_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI2_MMC_CARD, 0, 2),
	MUX(CLK_MOUT_CLKCMU_CIS_CLK7, "mout_clkcmu_cis_clk7", mout_clkcmu_cis_clk7_p,
	    CLK_CON_MUX_MUX_CLKCMU_CIS_CLK7, 0, 3),
	MUX(CLK_MOUT_CLKCMU_G3D_GLB, "mout_clkcmu_g3d_glb", mout_clkcmu_g3d_glb_p,
	    CLK_CON_MUX_MUX_CLKCMU_G3D_GLB, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CPUCL2_SWITCH, "mout_clkcmu_cpucl2_switch", mout_clkcmu_cpucl2_switch_p,
	    CLK_CON_MUX_MUX_CLKCMU_CPUCL2_SWITCH, 0, 3),
	MUX(CLK_MOUT_CLKCMU_GDC_SCSC, "mout_clkcmu_gdc_scsc", mout_clkcmu_gdc_scsc_p,
	    CLK_CON_MUX_MUX_CLKCMU_GDC_SCSC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_MISC_SSS, "mout_clkcmu_misc_sss", mout_clkcmu_misc_sss_p,
	    CLK_CON_MUX_MUX_CLKCMU_MISC_SSS, 0, 2),
	MUX(CLK_MOUT_CLKCMU_DISP_NOC, "mout_clkcmu_disp_noc", mout_clkcmu_disp_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_DISP_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_EH_NOC, "mout_clkcmu_eh_noc", mout_clkcmu_eh_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_EH_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_CMU_BOOST_OPTION1, "mout_clkcmu_cmu_boost_option1", mout_clkcmu_cmu_boost_option1_p,
	    CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST_OPTION1, 0, 1),
	MUX(CLK_MOUT_CLKCMU_TOP_BOOST_OPTION1, "mout_clkcmu_top_boost_option1", mout_clkcmu_top_boost_option1_p,
	    CLK_CON_MUX_MUX_CLKCMU_TOP_BOOST_OPTION1, 0, 1),
	MUX(CLK_MOUT_CLKCMU_PDP_NOC, "mout_clkcmu_pdp_noc", mout_clkcmu_pdp_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_PDP_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_TPU_UART, "mout_clkcmu_tpu_uart", mout_clkcmu_tpu_uart_p,
	    CLK_CON_MUX_MUX_CLKCMU_TPU_UART, 0, 2),
	MUX(CLK_MOUT_CLKCMU_TPU_TPUCTL, "mout_clkcmu_tpu_tpuctl", mout_clkcmu_tpu_tpuctl_p,
	    CLK_CON_MUX_MUX_CLKCMU_TPU_TPUCTL, 0, 3),
	MUX(CLK_MOUT_CLKCMU_G3D_SWITCH, "mout_clkcmu_g3d_switch", mout_clkcmu_g3d_switch_p,
	    CLK_CON_MUX_MUX_CLKCMU_G3D_SWITCH, 0, 3),
	MUX(CLK_MOUT_CLKCMU_G3D_NOCD, "mout_clkcmu_g3d_nocd", mout_clkcmu_g3d_nocd_p,
	    CLK_CON_MUX_MUX_CLKCMU_G3D_NOCD, 0, 3),
	MUX(CLK_MOUT_CLKCMU_AUR_AUR, "mout_clkcmu_aur_aur", mout_clkcmu_aur_aur_p,
	    CLK_CON_MUX_MUX_CLKCMU_AUR_AUR, 0, 3),
	MUX(CLK_MOUT_CLKCMU_AUR_NOC, "mout_clkcmu_aur_noc", mout_clkcmu_aur_noc_p,
	    CLK_CON_MUX_MUX_CLKCMU_AUR_NOC, 0, 3),
	MUX(CLK_MOUT_CLKCMU_AUR_AURCTL, "mout_clkcmu_aur_aurctl", mout_clkcmu_aur_aurctl_p,
	    CLK_CON_MUX_MUX_CLKCMU_AUR_AURCTL, 0, 3),
};

static const struct samsung_div_clock top_div_clks[] __initconst = {
	DIV(CLK_CLKCMU_G3D_SWITCH, "clkcmu_g3d_switch", "gout_clkcmu_g3d_switch",
	    CLK_CON_DIV_CLKCMU_G3D_SWITCH, 0, 3),
	DIV(CLK_CLKCMU_PERIC0_NOC, "clkcmu_peric0_noc", "gout_clkcmu_peric0_noc",
	    CLK_CON_DIV_CLKCMU_PERIC0_NOC, 0, 4),
	DIV(CLK_CLKCMU_MISC_NOC, "clkcmu_misc_noc", "gout_clkcmu_misc_noc",
	    CLK_CON_DIV_CLKCMU_MISC_NOC, 0, 4),
	DIV(CLK_CLKCMU_HSI1_NOC, "clkcmu_hsi1_noc", "gout_clkcmu_hsi1_noc",
	    CLK_CON_DIV_CLKCMU_HSI1_NOC, 0, 4),
	DIV(CLK_CLKCMU_DPU_NOC, "clkcmu_dpu_noc", "gout_clkcmu_dpu_noc",
	    CLK_CON_DIV_CLKCMU_DPU_NOC, 0, 4),
	DIV(CLK_CLKCMU_MFC_MFC, "clkcmu_mfc_mfc", "gout_clkcmu_mfc_mfc",
	    CLK_CON_DIV_CLKCMU_MFC_MFC, 0, 4),
	DIV(CLK_CLKCMU_G2D_G2D, "clkcmu_g2d_g2d", "gout_clkcmu_g2d_g2d",
	    CLK_CON_DIV_CLKCMU_G2D_G2D, 0, 4),
	DIV(CLK_CLKCMU_HSI0_USB31DRD, "clkcmu_hsi0_usb31drd", "gout_clkcmu_hsi0_usb31drd",
	    CLK_CON_DIV_CLKCMU_HSI0_USB31DRD, 0, 5),
	DIV(CLK_CLKCMU_CSIS_NOC, "clkcmu_csis_noc", "gout_clkcmu_csis_noc",
	    CLK_CON_DIV_CLKCMU_CSIS_NOC, 0, 4),
	DIV(CLK_CLKCMU_PERIC1_NOC, "clkcmu_peric1_noc", "gout_clkcmu_peric1_noc",
	    CLK_CON_DIV_CLKCMU_PERIC1_NOC, 0, 4),
	DIV(CLK_CLKCMU_CPUCL0_SWITCH, "clkcmu_cpucl0_switch", "gout_clkcmu_cpucl0_switch",
	    CLK_CON_DIV_CLKCMU_CPUCL0_SWITCH, 0, 3),
	DIV(CLK_CLKCMU_NOCL0_NOC, "clkcmu_nocl0_noc", "gout_clkcmu_nocl0_noc",
	    CLK_CON_DIV_CLKCMU_NOCL0_NOC, 0, 4),
	DIV(CLK_CLKCMU_ITP_NOC, "clkcmu_itp_noc", "gout_clkcmu_itp_noc",
	    CLK_CON_DIV_CLKCMU_ITP_NOC, 0, 4),
	DIV(CLK_CLKCMU_G3AA_G3AA, "clkcmu_g3aa_g3aa", "gout_clkcmu_g3aa_g3aa",
	    CLK_CON_DIV_CLKCMU_G3AA_G3AA, 0, 4),
	DIV(CLK_CLKCMU_MCSC_ITSC, "clkcmu_mcsc_itsc", "gout_clkcmu_mcsc_itsc",
	    CLK_CON_DIV_CLKCMU_MCSC_ITSC, 0, 4),
	DIV(CLK_CLKCMU_G2D_MSCL, "clkcmu_g2d_mscl", "gout_clkcmu_g2d_mscl",
	    CLK_CON_DIV_CLKCMU_G2D_MSCL, 0, 4),
	DIV(CLK_CLKCMU_HPM, "clkcmu_hpm", "gout_clkcmu_hpm",
	    CLK_CON_DIV_CLKCMU_HPM, 0, 2),
	DIV(CLK_CLKCMU_HSI2_PCIE, "clkcmu_hsi2_pcie", "gout_clkcmu_hsi2_pcie",
	    CLK_CON_DIV_CLKCMU_HSI2_PCIE, 0, 3),
	DIV(CLK_CLKCMU_CPUCL0_DBG, "clkcmu_cpucl0_dbg", "gout_clkcmu_cpucl0_dbg_noc",
	    CLK_CON_DIV_CLKCMU_CPUCL0_DBG, 0, 4),
	DIV(CLK_CLKCMU_CIS_CLK0, "clkcmu_cis_clk0", "gout_clkcmu_cis_clk0",
	    CLK_CON_DIV_CLKCMU_CIS_CLK0, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK1, "clkcmu_cis_clk1", "gout_clkcmu_cis_clk1",
	    CLK_CON_DIV_CLKCMU_CIS_CLK1, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK2, "clkcmu_cis_clk2", "gout_clkcmu_cis_clk2",
	    CLK_CON_DIV_CLKCMU_CIS_CLK2, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK3, "clkcmu_cis_clk3", "gout_clkcmu_cis_clk3",
	    CLK_CON_DIV_CLKCMU_CIS_CLK3, 0, 5),
	DIV(CLK_CLKCMU_BO_NOC, "clkcmu_bo_noc", "gout_clkcmu_bo_noc",
	    CLK_CON_DIV_CLKCMU_BO_NOC, 0, 4),
	DIV(CLK_CLKCMU_HSI2_UFS_EMBD, "clkcmu_hsi2_ufs_embd", "gout_clkcmu_hsi2_ufs_embd",
	    CLK_CON_DIV_CLKCMU_HSI2_UFS_EMBD, 0, 4),
	DIV(CLK_CLKCMU_HSI0_DPGTC, "clkcmu_hsi0_dpgtc", "gout_clkcmu_hsi0_dpgtc",
	    CLK_CON_DIV_CLKCMU_HSI0_DPGTC, 0, 4),
	DIV(CLK_DOUT_CLK_CMU_CMUREF, "dout_clk_cmu_cmuref", "gout_clkcmu_top_cmuref",
	    CLK_CON_DIV_DIV_CLK_CMU_CMUREF, 0, 2),
	DIV(CLK_CLKCMU_MIF_NOCP, "clkcmu_mif_nocp", "gout_clkcmu_mif_nocp",
	    CLK_CON_DIV_CLKCMU_MIF_NOCP, 0, 4),
	DIV(CLK_CLKCMU_PERIC0_IP, "clkcmu_peric0_ip", "gout_clkcmu_peric0_ip",
	    CLK_CON_DIV_CLKCMU_PERIC0_IP, 0, 4),
	DIV(CLK_CLKCMU_PERIC1_IP, "clkcmu_peric1_ip", "gout_clkcmu_peric1_ip",
	    CLK_CON_DIV_CLKCMU_PERIC1_IP, 0, 4),
	DIV(CLK_CLKCMU_TPU_NOC, "clkcmu_tpu_noc", "gout_clkcmu_tpu_noc",
	    CLK_CON_DIV_CLKCMU_TPU_NOC, 0, 4),
	DIV(CLK_CLKCMU_PDP_VRA, "clkcmu_pdp_vra", "gout_clkcmu_pdp_vra",
	    CLK_CON_DIV_CLKCMU_PDP_VRA, 0, 4),
	DIV(CLK_CLKCMU_CPUCL1_SWITCH, "clkcmu_cpucl1_switch", "gout_clkcmu_cpucl1_switch",
	    CLK_CON_DIV_CLKCMU_CPUCL1_SWITCH, 0, 3),
	DIV(CLK_CLKCMU_HSI1_PCIE, "clkcmu_hsi1_pcie", "gout_clkcmu_hsi1_pcie",
	    CLK_CON_DIV_CLKCMU_HSI1_PCIE, 0, 3),
	DIV(CLK_CLKCMU_HSI0_NOC, "clkcmu_hsi0_noc", "gout_clkcmu_hsi0_noc",
	    CLK_CON_DIV_CLKCMU_HSI0_NOC, 0, 4),
	DIV(CLK_CLKCMU_IPP_NOC, "clkcmu_ipp_noc", "gout_clkcmu_ipp_noc",
	    CLK_CON_DIV_CLKCMU_IPP_NOC, 0, 4),
	DIV(CLK_CLKCMU_CIS_CLK4, "clkcmu_cis_clk4", "gout_clkcmu_cis_clk4",
	    CLK_CON_DIV_CLKCMU_CIS_CLK4, 0, 5),
	DIV(CLK_DOUT_CLKCMU_CMU_BOOST, "dout_clkcmu_cmu_boost", "gout_clkcmu_cmu_boost",
	    CLK_CON_DIV_DIV_CLKCMU_CMU_BOOST, 0, 2),
	DIV(CLK_CLKCMU_TNR_NOC, "clkcmu_tnr_noc", "gout_clkcmu_tnr_noc",
	    CLK_CON_DIV_CLKCMU_TNR_NOC, 0, 4),
	DIV(CLK_CLKCMU_NOCL2A_NOC, "clkcmu_nocl2a_noc", "gout_clkcmu_nocl2a_noc",
	    CLK_CON_DIV_CLKCMU_NOCL2A_NOC, 0, 4),
	DIV(CLK_CLKCMU_NOCL1A_NOC, "clkcmu_nocl1a_noc", "gout_clkcmu_nocl1a_noc",
	    CLK_CON_DIV_CLKCMU_NOCL1A_NOC, 0, 4),
	DIV(CLK_CLKCMU_NOCL1B_NOC, "clkcmu_nocl1b_noc", "gout_clkcmu_nocl1b_noc",
	    CLK_CON_DIV_CLKCMU_NOCL1B_NOC, 0, 4),
	DIV(CLK_CLKCMU_CIS_CLK5, "clkcmu_cis_clk5", "gout_clkcmu_cis_clk5",
	    CLK_CON_DIV_CLKCMU_CIS_CLK5, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK6, "clkcmu_cis_clk6", "gout_clkcmu_cis_clk6",
	    CLK_CON_DIV_CLKCMU_CIS_CLK6, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK7, "clkcmu_cis_clk7", "gout_clkcmu_cis_clk7",
	    CLK_CON_DIV_CLKCMU_CIS_CLK7, 0, 5),
	DIV(CLK_CLKCMU_DNS_NOC, "clkcmu_dns_noc", "gout_clkcmu_dns_noc",
	    CLK_CON_DIV_CLKCMU_DNS_NOC, 0, 4),
	DIV(CLK_CLKCMU_GDC_GDC0, "clkcmu_gdc_gdc0", "gout_clkcmu_gdc_gdc0",
	    CLK_CON_DIV_CLKCMU_GDC_GDC0, 0, 4),
	DIV(CLK_CLKCMU_GDC_GDC1, "clkcmu_gdc_gdc1", "gout_clkcmu_gdc_gdc1",
	    CLK_CON_DIV_CLKCMU_GDC_GDC1, 0, 4),
	DIV(CLK_CLKCMU_MCSC_MCSC, "clkcmu_mcsc_mcsc", "gout_clkcmu_mcsc_mcsc",
	    CLK_CON_DIV_CLKCMU_MCSC_MCSC, 0, 4),
	DIV(CLK_CLKCMU_TPU_TPU, "clkcmu_tpu_tpu", "gout_clkcmu_tpu_tpu",
	    CLK_CON_DIV_CLKCMU_TPU_TPU, 0, 4),
	DIV(CLK_CLKCMU_HSI2_NOC, "clkcmu_hsi2_noc", "gout_clkcmu_hsi2_noc",
	    CLK_CON_DIV_CLKCMU_HSI2_NOC, 0, 4),
	DIV(CLK_CLKCMU_HSI2_MMC_CARD, "clkcmu_hsi2_mmc_card", "gout_clkcmu_hsi2_mmccard",
	    CLK_CON_DIV_CLKCMU_HSI2_MMC_CARD, 0, 9),
	DIV(CLK_CLKCMU_G3D_GLB, "clkcmu_g3d_glb", "gout_clkcmu_g3d_glb",
	    CLK_CON_DIV_CLKCMU_G3D_GLB, 0, 4),
	DIV(CLK_CLKCMU_CPUCL2_SWITCH, "clkcmu_cpucl2_switch", "gout_clkcmu_cpucl2_switch",
	    CLK_CON_DIV_CLKCMU_CPUCL2_SWITCH, 0, 3),
	DIV(CLK_CLKCMU_GDC_SCSC, "clkcmu_gdc_scsc", "gout_clkcmu_gdc_scsc",
	    CLK_CON_DIV_CLKCMU_GDC_SCSC, 0, 4),
	DIV(CLK_CLKCMU_MISC_SSS, "clkcmu_misc_sss", "gout_clkcmu_misc_sss",
	    CLK_CON_DIV_CLKCMU_MISC_SSS, 0, 4),
	DIV(CLK_CLKCMU_DISP_NOC, "clkcmu_disp_noc", "gout_clkcmu_disp_noc",
	    CLK_CON_DIV_CLKCMU_DISP_NOC, 0, 4),
	DIV(CLK_CLKCMU_EH_NOC, "clkcmu_eh_noc", "gout_clkcmu_eh_noc",
	    CLK_CON_DIV_CLKCMU_EH_NOC, 0, 4),
	DIV(CLK_CLKCMU_PDP_NOC, "clkcmu_pdp_noc", "gout_clkcmu_pdp_noc",
	    CLK_CON_DIV_CLKCMU_PDP_NOC, 0, 4),
	DIV(CLK_CLKCMU_TPU_UART, "clkcmu_tpu_uart", "gout_clkcmu_tpu_uart",
	    CLK_CON_DIV_CLKCMU_TPU_UART, 0, 4),
	DIV(CLK_CLKCMU_TPU_TPUCTL, "clkcmu_tpu_tpuctl", "gout_clkcmu_tpu_tpuctl",
	    CLK_CON_DIV_CLKCMU_TPU_TPUCTL, 0, 4),
	DIV(CLK_PLL_SHARED0_DIV5, "pll_shared0_div5", "fout_shared0_pll",
	    CLK_CON_DIV_PLL_SHARED0_DIV5, 0, 3),
	DIV(CLK_CLKCMU_G3D_NOCD, "clkcmu_g3d_nocd", "gout_clkcmu_g3d_nocd",
	    CLK_CON_DIV_CLKCMU_G3D_NOCD, 0, 4),
	DIV(CLK_CLKCMU_AUR_AUR, "clkcmu_aur_aur", "gout_clkcmu_aur_aur",
	    CLK_CON_DIV_CLKCMU_AUR_AUR, 0, 4),
	DIV(CLK_CLKCMU_AUR_NOC, "clkcmu_aur_noc", "gout_clkcmu_aur_noc",
	    CLK_CON_DIV_CLKCMU_AUR_NOC, 0, 4),
	DIV(CLK_CLKCMU_AUR_AURCTL, "clkcmu_aur_aurctl", "gout_clkcmu_aur_aurctl",
	    CLK_CON_DIV_CLKCMU_AUR_AURCTL, 0, 4),
	DIV(CLK_PLL_SHARED0_DIV2, "pll_shared0_div2", "fout_shared0_pll",
	    CLK_CON_DIV_PLL_SHARED0_DIV2, 0, 1),
	DIV(CLK_PLL_SHARED0_DIV4, "pll_shared0_div4", "pll_shared0_div2",
	    CLK_CON_DIV_PLL_SHARED0_DIV4, 0, 1),
	DIV(CLK_PLL_SHARED0_DIV3, "pll_shared0_div3", "fout_shared0_pll",
	    CLK_CON_DIV_PLL_SHARED0_DIV3, 0, 2),
	DIV(CLK_PLL_SHARED1_DIV2, "pll_shared1_div2", "fout_shared1_pll",
	    CLK_CON_DIV_PLL_SHARED1_DIV2, 0, 1),
	DIV(CLK_PLL_SHARED1_DIV4, "pll_shared1_div4", "pll_shared1_div2",
	    CLK_CON_DIV_PLL_SHARED1_DIV4, 0, 1),
	DIV(CLK_PLL_SHARED1_DIV3, "pll_shared1_div3", "fout_shared1_pll",
	    CLK_CON_DIV_PLL_SHARED1_DIV3, 0, 2),
	DIV(CLK_PLL_SHARED2_DIV2, "pll_shared2_div2", "fout_shared2_pll",
	    CLK_CON_DIV_PLL_SHARED2_DIV2, 0, 1),
	DIV(CLK_PLL_SHARED3_DIV2, "pll_shared3_div2", "fout_shared3_pll",
	    CLK_CON_DIV_PLL_SHARED3_DIV2, 0, 1),
};

static const struct samsung_gate_clock top_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CLKCMU_HSI1_NOC, "gout_clkcmu_hsi1_noc", "mout_clkcmu_hsi1_noc",
	     CLK_CON_GAT_GATE_CLKCMU_HSI1_NOC, 21, 0, 0),
	GATE(CLK_CLKCMU_MIF_SWITCH, "clkcmu_mif_switch", "mout_clkcmu_mif_switch",
	     CLK_CON_GAT_CLKCMU_MIF_SWITCH, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_MFC_MFC, "gout_clkcmu_mfc_mfc", "mout_clkcmu_mfc_mfc",
	     CLK_CON_GAT_GATE_CLKCMU_MFC_MFC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_G2D_G2D, "gout_clkcmu_g2d_g2d", "mout_clkcmu_g2d_g2d",
	     CLK_CON_GAT_GATE_CLKCMU_G2D_G2D, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI0_USB31DRD, "gout_clkcmu_hsi0_usb31drd", "mout_clkcmu_hsi0_usb31drd",
	     CLK_CON_GAT_GATE_CLKCMU_HSI0_USB31DRD, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI2_NOC, "gout_clkcmu_hsi2_noc", "mout_clkcmu_hsi2_noc",
	     CLK_CON_GAT_GATE_CLKCMU_HSI2_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_DPU_NOC, "gout_clkcmu_dpu_noc", "mout_clkcmu_dpu_noc",
	     CLK_CON_GAT_GATE_CLKCMU_DPU_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_G3D_SWITCH, "gout_clkcmu_g3d_switch", "mout_clkcmu_g3d_switch",
	     CLK_CON_GAT_GATE_CLKCMU_G3D_SWITCH, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_MISC_NOC, "gout_clkcmu_misc_noc", "mout_clkcmu_misc_noc",
	     CLK_CON_GAT_GATE_CLKCMU_MISC_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CSIS_NOC, "gout_clkcmu_csis_noc", "mout_clkcmu_csis_noc",
	     CLK_CON_GAT_GATE_CLKCMU_CSIS_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_PERIC0_NOC, "gout_clkcmu_peric0_noc", "mout_clkcmu_peric0_noc",
	     CLK_CON_GAT_GATE_CLKCMU_PERIC0_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_PERIC1_NOC, "gout_clkcmu_peric1_noc", "mout_clkcmu_peric1_noc",
	     CLK_CON_GAT_GATE_CLKCMU_PERIC1_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CPUCL0_SWITCH, "gout_clkcmu_cpucl0_switch", "mout_clkcmu_cpucl0_switch",
	     CLK_CON_GAT_GATE_CLKCMU_CPUCL0_SWITCH, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_NOCL0_NOC, "gout_clkcmu_nocl0_noc", "mout_clkcmu_nocl0_noc",
	     CLK_CON_GAT_GATE_CLKCMU_NOCL0_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_ITP_NOC, "gout_clkcmu_itp_noc", "mout_clkcmu_itp_noc",
	     CLK_CON_GAT_GATE_CLKCMU_ITP_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_G3AA_G3AA, "gout_clkcmu_g3aa_g3aa", "mout_clkcmu_g3aa_g3aa",
	     CLK_CON_GAT_GATE_CLKCMU_G3AA_G3AA, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_MCSC_ITSC, "gout_clkcmu_mcsc_itsc", "mout_clkcmu_mcsc_itsc",
	     CLK_CON_GAT_GATE_CLKCMU_MCSC_ITSC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_G2D_MSCL, "gout_clkcmu_g2d_mscl", "mout_clkcmu_g2d_mscl",
	     CLK_CON_GAT_GATE_CLKCMU_G2D_MSCL, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HPM, "gout_clkcmu_hpm", "mout_clkcmu_hpm",
	     CLK_CON_GAT_GATE_CLKCMU_HPM, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI2_PCIE, "gout_clkcmu_hsi2_pcie", "mout_clkcmu_hsi2_pcie",
	     CLK_CON_GAT_GATE_CLKCMU_HSI2_PCIE, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CPUCL0_DBG_NOC, "gout_clkcmu_cpucl0_dbg_noc", "mout_clkcmu_cpucl0_dbg",
	     CLK_CON_GAT_GATE_CLKCMU_CPUCL0_DBG_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK0, "gout_clkcmu_cis_clk0", "mout_clkcmu_cis_clk0",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK0, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK1, "gout_clkcmu_cis_clk1", "mout_clkcmu_cis_clk1",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK1, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK3, "gout_clkcmu_cis_clk3", "mout_clkcmu_cis_clk3",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK3, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK2, "gout_clkcmu_cis_clk2", "mout_clkcmu_cis_clk2",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK2, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_BO_NOC, "gout_clkcmu_bo_noc", "mout_clkcmu_bo_noc",
	     CLK_CON_GAT_GATE_CLKCMU_BO_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI2_UFS_EMBD, "gout_clkcmu_hsi2_ufs_embd", "mout_clkcmu_hsi2_ufs_embd",
	     CLK_CON_GAT_GATE_CLKCMU_HSI2_UFS_EMBD, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI0_DPGTC, "gout_clkcmu_hsi0_dpgtc", "mout_clkcmu_hsi0_dpgtc",
	     CLK_CON_GAT_GATE_CLKCMU_HSI0_DPGTC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_MIF_NOCP, "gout_clkcmu_mif_nocp", "mout_clkcmu_mif_nocp",
	     CLK_CON_GAT_GATE_CLKCMU_MIF_NOCP, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_PERIC0_IP, "gout_clkcmu_peric0_ip", "mout_clkcmu_peric0_ip",
	     CLK_CON_GAT_GATE_CLKCMU_PERIC0_IP, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_PERIC1_IP, "gout_clkcmu_peric1_ip", "mout_clkcmu_peric1_ip",
	     CLK_CON_GAT_GATE_CLKCMU_PERIC1_IP, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_TPU_NOC, "gout_clkcmu_tpu_noc", "mout_clkcmu_tpu_noc",
	     CLK_CON_GAT_GATE_CLKCMU_TPU_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI0_USBDPDBG, "gout_clkcmu_hsi0_usbdpdbg", "mout_clkcmu_hsi0_usbdpdbg",
	     CLK_CON_GAT_GATE_CLKCMU_HSI0_USBDPDBG, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_PDP_VRA, "gout_clkcmu_pdp_vra", "mout_clkcmu_pdp_vra",
	     CLK_CON_GAT_GATE_CLKCMU_PDP_VRA, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CPUCL1_SWITCH, "gout_clkcmu_cpucl1_switch", "mout_clkcmu_cpucl1_switch",
	     CLK_CON_GAT_GATE_CLKCMU_CPUCL1_SWITCH, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI1_PCIE, "gout_clkcmu_hsi1_pcie", "mout_clkcmu_hsi1_pcie",
	     CLK_CON_GAT_GATE_CLKCMU_HSI1_PCIE, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI0_NOC, "gout_clkcmu_hsi0_noc", "mout_clkcmu_hsi0_noc",
	     CLK_CON_GAT_GATE_CLKCMU_HSI0_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_IPP_NOC, "gout_clkcmu_ipp_noc", "mout_clkcmu_ipp_noc",
	     CLK_CON_GAT_GATE_CLKCMU_IPP_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK4, "gout_clkcmu_cis_clk4", "mout_clkcmu_cis_clk4",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK4, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_TNR_NOC, "gout_clkcmu_tnr_noc", "mout_clkcmu_tnr_noc",
	     CLK_CON_GAT_GATE_CLKCMU_TNR_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_NOCL2A_NOC, "gout_clkcmu_nocl2a_noc", "mout_clkcmu_nocl2a_noc",
	     CLK_CON_GAT_GATE_CLKCMU_NOCL2A_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_NOCL1A_NOC, "gout_clkcmu_nocl1a_noc", "mout_clkcmu_nocl1a_noc",
	     CLK_CON_GAT_GATE_CLKCMU_NOCL1A_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_NOCL1B_NOC, "gout_clkcmu_nocl1b_noc", "mout_clkcmu_nocl1b_noc",
	     CLK_CON_GAT_GATE_CLKCMU_NOCL1B_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK5, "gout_clkcmu_cis_clk5", "mout_clkcmu_cis_clk5",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK5, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK6, "gout_clkcmu_cis_clk6", "mout_clkcmu_cis_clk6",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK6, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CIS_CLK7, "gout_clkcmu_cis_clk7", "mout_clkcmu_cis_clk7",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK7, 21, 0, 0),
	GATE(CLK_CLKCMU_CPUCL0_BOOST, "clkcmu_cpucl0_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_CPUCL0_BOOST, 21, 0, 0),
	GATE(CLK_CLKCMU_CPUCL1_BOOST, "clkcmu_cpucl1_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_CPUCL1_BOOST, 21, 0, 0),
	GATE(CLK_CLKCMU_NOCL1B_BOOST, "clkcmu_nocl1b_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_NOCL1B_BOOST, 21, 0, 0),
	GATE(CLK_CLKCMU_NOCL2A_BOOST, "clkcmu_nocl2a_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_NOCL2A_BOOST, 21, 0, 0),
	GATE(CLK_CLKCMU_NOCL1A_BOOST, "clkcmu_nocl1a_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_NOCL1A_BOOST, 21, 0, 0),
	GATE(CLK_CLKCMU_NOCL0_BOOST, "clkcmu_nocl0_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_NOCL0_BOOST, 21, 0, 0),
	GATE(CLK_CLKCMU_MIF_BOOST, "clkcmu_mif_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_MIF_BOOST, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_DNS_NOC, "gout_clkcmu_dns_noc", "mout_clkcmu_dns_noc",
	     CLK_CON_GAT_GATE_CLKCMU_DNS_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_GDC_GDC0, "gout_clkcmu_gdc_gdc0", "mout_clkcmu_gdc_gdc0",
	     CLK_CON_GAT_GATE_CLKCMU_GDC_GDC0, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_GDC_GDC1, "gout_clkcmu_gdc_gdc1", "mout_clkcmu_gdc_gdc1",
	     CLK_CON_GAT_GATE_CLKCMU_GDC_GDC1, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_MCSC_MCSC, "gout_clkcmu_mcsc_mcsc", "mout_clkcmu_mcsc_mcsc",
	     CLK_CON_GAT_GATE_CLKCMU_MCSC_MCSC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_TPU_TPU, "gout_clkcmu_tpu_tpu", "mout_clkcmu_tpu_tpu",
	     CLK_CON_GAT_GATE_CLKCMU_TPU_TPU, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CMU_BOOST, "gout_clkcmu_cmu_boost", "mout_clkcmu_cmu_boost",
	     CLK_CON_GAT_GATE_CLKCMU_CMU_BOOST, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_HSI2_MMCCARD, "gout_clkcmu_hsi2_mmccard", "mout_clkcmu_hsi2_mmc_card",
	     CLK_CON_GAT_GATE_CLKCMU_HSI2_MMCCARD, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_G3D_GLB, "gout_clkcmu_g3d_glb", "mout_clkcmu_g3d_glb",
	     CLK_CON_GAT_GATE_CLKCMU_G3D_GLB, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_CPUCL2_SWITCH, "gout_clkcmu_cpucl2_switch", "mout_clkcmu_cpucl2_switch",
	     CLK_CON_GAT_GATE_CLKCMU_CPUCL2_SWITCH, 21, 0, 0),
	GATE(CLK_CLKCMU_CPUCL2_BOOST, "clkcmu_cpucl2_boost", "mout_clkcmu_cmu_boost_option1",
	     CLK_CON_GAT_CLKCMU_CPUCL2_BOOST, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_GDC_SCSC, "gout_clkcmu_gdc_scsc", "mout_clkcmu_gdc_scsc",
	     CLK_CON_GAT_GATE_CLKCMU_GDC_SCSC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_MISC_SSS, "gout_clkcmu_misc_sss", "mout_clkcmu_misc_sss",
	     CLK_CON_GAT_GATE_CLKCMU_MISC_SSS, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_DISP_NOC, "gout_clkcmu_disp_noc", "mout_clkcmu_disp_noc",
	     CLK_CON_GAT_GATE_CLKCMU_DISP_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_EH_NOC, "gout_clkcmu_eh_noc", "mout_clkcmu_eh_noc",
	     CLK_CON_GAT_GATE_CLKCMU_EH_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_TOP_CMUREF, "gout_clkcmu_top_cmuref", "mout_clkcmu_top_cmuref",
	     CLK_CON_GAT_GATE_CLKCMU_TOP_CMUREF, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_PDP_NOC, "gout_clkcmu_pdp_noc", "mout_clkcmu_pdp_noc",
	     CLK_CON_GAT_GATE_CLKCMU_PDP_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_TPU_UART, "gout_clkcmu_tpu_uart", "mout_clkcmu_tpu_uart",
	     CLK_CON_GAT_GATE_CLKCMU_TPU_UART, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_TPU_TPUCTL, "gout_clkcmu_tpu_tpuctl", "mout_clkcmu_tpu_tpuctl",
	     CLK_CON_GAT_GATE_CLKCMU_TPU_TPUCTL, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_G3D_NOCD, "gout_clkcmu_g3d_nocd", "mout_clkcmu_g3d_nocd",
	     CLK_CON_GAT_GATE_CLKCMU_G3D_NOCD, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_AUR_AUR, "gout_clkcmu_aur_aur", "mout_clkcmu_aur_aur",
	     CLK_CON_GAT_GATE_CLKCMU_AUR_AUR, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_AUR_NOC, "gout_clkcmu_aur_noc", "mout_clkcmu_aur_noc",
	     CLK_CON_GAT_GATE_CLKCMU_AUR_NOC, 21, 0, 0),
	GATE(CLK_GOUT_CLKCMU_AUR_AURCTL, "gout_clkcmu_aur_aurctl", "mout_clkcmu_aur_aurctl",
	     CLK_CON_GAT_GATE_CLKCMU_AUR_AURCTL, 21, 0, 0),
};

static const struct samsung_cmu_info top_cmu_info __initconst = {
	.pll_clks		= top_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(top_pll_clks),
	.mux_clks		= top_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(top_mux_clks),
	.div_clks		= top_div_clks,
	.nr_div_clks		= ARRAY_SIZE(top_div_clks),
	.gate_clks		= top_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(top_gate_clks),
	.nr_clk_ids		= CLKS_NR_TOP,
	.clk_regs		= top_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(top_clk_regs),
	.auto_clock_gate	= true,
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.option_offset		= CMU_CMU_TOP_CONTROLLER_OPTION,
};

static void __init gs201_cmu_top_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &top_cmu_info);
}

/* Register CMU_TOP early, as it's a dependency for other early domains */
CLK_OF_DECLARE(gs201_cmu_top, "google,gs201-cmu-top",
	       gs201_cmu_top_init);

/* ---- CMU_DPU ----------------------------------------------------------- */

/* Register Offset definitions for CMU_DPU (0x1c000000) */
#define DPU_CMU_DPU_CONTROLLER_OPTION 0x0800
#define PLL_CON0_MUX_CLKCMU_DPU_NOC_USER                                         0x0600
#define CLK_CON_DIV_DIV_CLK_DPU_NOCP                                             0x1800
#define CLK_CON_GAT_CLK_BLK_DPU_UID_DPU_CMU_DPU_IPCLKPORT_PCLK                   0x2000
#define CLK_CON_GAT_CLK_BLK_DPU_UID_RSTNSYNC_CLK_DPU_OSCCLK_IPCLKPORT_CLK        0x200c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_AD_APB_DPU_DMA_IPCLKPORT_PCLKM              0x2010
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DMA                     0x2014
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DPP                     0x2018
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_D_TZPC_DPU_IPCLKPORT_PCLK                   0x201c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_GPC_DPU_IPCLKPORT_PCLK                      0x2020
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D0_DPU_IPCLKPORT_I_CLK            0x2024
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D1_DPU_IPCLKPORT_I_CLK            0x2028
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D2_DPU_IPCLKPORT_I_CLK            0x202c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_ACLK                   0x2030
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_PCLK                   0x2034
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_ACLK                   0x2038
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_PCLK                   0x203c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_ACLK                   0x2040
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_PCLK                   0x2044
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCD_IPCLKPORT_CLK         0x2048
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCP_IPCLKPORT_CLK         0x204c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SLH_AXI_MI_P_DPU_IPCLKPORT_I_CLK            0x2050
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_ACLK                    0x2054
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_PCLK                    0x2058
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_ACLK                    0x205c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_PCLK                    0x2060
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_ACLK                    0x2064
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_PCLK                    0x2068
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S1               0x206c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S2               0x2070
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S1               0x2074
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S2               0x2078
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S1               0x207c
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S2               0x2080
#define CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSREG_DPU_IPCLKPORT_PCLK                   0x2084

#define QCH_CON_DPUF_QCH_DPU_DMA                                                        0x3014
#define QCH_CON_DPUF_QCH_DPU_DPP                                                        0x3018
#define QCH_CON_DPU_CMU_DPU_QCH                                                         0x301c
#define QCH_CON_D_TZPC_DPU_QCH                                                          0x3020
#define QCH_CON_GPC_DPU_QCH                                                             0x3024
#define QCH_CON_LH_AXI_SI_D0_DPU_QCH                                                    0x3028
#define QCH_CON_LH_AXI_SI_D1_DPU_QCH                                                    0x302c
#define QCH_CON_LH_AXI_SI_D2_DPU_QCH                                                    0x3030
#define QCH_CON_PPMU_DPUD0_QCH                                                          0x3038
#define QCH_CON_PPMU_DPUD1_QCH                                                          0x303c
#define QCH_CON_PPMU_DPUD2_QCH                                                          0x3040
#define QCH_CON_SLH_AXI_MI_P_DPU_QCH                                                    0x3044
#define QCH_CON_SSMT_DPU0_QCH                                                           0x3048
#define QCH_CON_SSMT_DPU1_QCH                                                           0x304c
#define QCH_CON_SSMT_DPU2_QCH                                                           0x3050
#define QCH_CON_SYSMMU_DPUD0_QCH_S1                                                     0x3054
#define QCH_CON_SYSMMU_DPUD0_QCH_S2                                                     0x3058
#define QCH_CON_SYSMMU_DPUD1_QCH_S1                                                     0x305c
#define QCH_CON_SYSMMU_DPUD1_QCH_S2                                                     0x3060
#define QCH_CON_SYSMMU_DPUD2_QCH_S1                                                     0x3064
#define QCH_CON_SYSMMU_DPUD2_QCH_S2                                                     0x3068
#define QCH_CON_SYSREG_DPU_QCH                                                          0x306c

static const unsigned long dpu_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_DPU_NOC_USER,
	CLK_CON_DIV_DIV_CLK_DPU_NOCP,
	CLK_CON_GAT_CLK_BLK_DPU_UID_DPU_CMU_DPU_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_DPU_UID_RSTNSYNC_CLK_DPU_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_AD_APB_DPU_DMA_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DMA,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DPP,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_D_TZPC_DPU_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_GPC_DPU_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D0_DPU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D1_DPU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D2_DPU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCD_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SLH_AXI_MI_P_DPU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S1,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S1,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S1,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSREG_DPU_IPCLKPORT_PCLK,
	DPU_CMU_DPU_CONTROLLER_OPTION,
	QCH_CON_DPUF_QCH_DPU_DMA,
	QCH_CON_DPUF_QCH_DPU_DPP,
	QCH_CON_DPU_CMU_DPU_QCH,
	QCH_CON_D_TZPC_DPU_QCH,
	QCH_CON_GPC_DPU_QCH,
	QCH_CON_LH_AXI_SI_D0_DPU_QCH,
	QCH_CON_LH_AXI_SI_D1_DPU_QCH,
	QCH_CON_LH_AXI_SI_D2_DPU_QCH,
	QCH_CON_PPMU_DPUD0_QCH,
	QCH_CON_PPMU_DPUD1_QCH,
	QCH_CON_PPMU_DPUD2_QCH,
	QCH_CON_SLH_AXI_MI_P_DPU_QCH,
	QCH_CON_SSMT_DPU0_QCH,
	QCH_CON_SSMT_DPU1_QCH,
	QCH_CON_SSMT_DPU2_QCH,
	QCH_CON_SYSMMU_DPUD0_QCH_S1,
	QCH_CON_SYSMMU_DPUD0_QCH_S2,
	QCH_CON_SYSMMU_DPUD1_QCH_S1,
	QCH_CON_SYSMMU_DPUD1_QCH_S2,
	QCH_CON_SYSMMU_DPUD2_QCH_S1,
	QCH_CON_SYSMMU_DPUD2_QCH_S2,
	QCH_CON_SYSREG_DPU_QCH,
};

/* List of parent clocks for Muxes in CMU_DPU */
PNAME(mout_clkcmu_dpu_noc_user_p) = { "oscclk", "clkcmu_dpu_noc" };

static const struct samsung_mux_clock dpu_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_DPU_NOC_USER, "mout_clkcmu_dpu_noc_user", mout_clkcmu_dpu_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_DPU_NOC_USER, 4, 1),
};

static const struct samsung_div_clock dpu_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_DPU_NOCP, "dout_clk_dpu_nocp", "mout_clkcmu_dpu_noc_user",
	    CLK_CON_DIV_DIV_CLK_DPU_NOCP, 0, 3),
};

static const struct samsung_gate_clock dpu_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_DPU_UID_DPU_CMU_DPU_IPCLKPORT_PCLK, "clk_blk_dpu_uid_dpu_cmu_dpu_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_CLK_BLK_DPU_UID_DPU_CMU_DPU_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSREG_DPU_IPCLKPORT_PCLK, "gout_blk_dpu_uid_sysreg_dpu_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSREG_DPU_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S1, "gout_blk_dpu_uid_sysmmu_dpud0_ipclkport_clk_s1", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S1, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SLH_AXI_MI_P_DPU_IPCLKPORT_I_CLK, "gout_blk_dpu_uid_slh_axi_mi_p_dpu_ipclkport_i_clk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SLH_AXI_MI_P_DPU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_LH_AXI_SI_D1_DPU_IPCLKPORT_I_CLK, "gout_blk_dpu_uid_lh_axi_si_d1_dpu_ipclkport_i_clk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D1_DPU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_LH_AXI_SI_D2_DPU_IPCLKPORT_I_CLK, "gout_blk_dpu_uid_lh_axi_si_d2_dpu_ipclkport_i_clk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D2_DPU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S1, "gout_blk_dpu_uid_sysmmu_dpud2_ipclkport_clk_s1", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S1, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S1, "gout_blk_dpu_uid_sysmmu_dpud1_ipclkport_clk_s1", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S1, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_ACLK, "gout_blk_dpu_uid_ppmu_dpud0_ipclkport_aclk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ppmu_dpud0_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_ACLK, "gout_blk_dpu_uid_ppmu_dpud1_ipclkport_aclk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ppmu_dpud1_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_ACLK, "gout_blk_dpu_uid_ppmu_dpud2_ipclkport_aclk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ppmu_dpud2_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCD_IPCLKPORT_CLK, "gout_blk_dpu_uid_rstnsync_clk_dpu_nocd_ipclkport_clk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCD_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCP_IPCLKPORT_CLK, "gout_blk_dpu_uid_rstnsync_clk_dpu_nocp_ipclkport_clk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_NOCP_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_DPU_UID_RSTNSYNC_CLK_DPU_OSCCLK_IPCLKPORT_CLK, "clk_blk_dpu_uid_rstnsync_clk_dpu_oscclk_ipclkport_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_DPU_UID_RSTNSYNC_CLK_DPU_OSCCLK_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_LH_AXI_SI_D0_DPU_IPCLKPORT_I_CLK, "gout_blk_dpu_uid_lh_axi_si_d0_dpu_ipclkport_i_clk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_LH_AXI_SI_D0_DPU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DMA, "gout_blk_dpu_uid_dpuf_ipclkport_aclk_dma", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DMA, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DPP, "gout_blk_dpu_uid_dpuf_ipclkport_aclk_dpp", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_DPUF_IPCLKPORT_ACLK_DPP, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_D_TZPC_DPU_IPCLKPORT_PCLK, "gout_blk_dpu_uid_d_tzpc_dpu_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_D_TZPC_DPU_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S2, "gout_blk_dpu_uid_sysmmu_dpud0_ipclkport_clk_s2", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD0_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S2, "gout_blk_dpu_uid_sysmmu_dpud1_ipclkport_clk_s2", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD1_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S2, "gout_blk_dpu_uid_sysmmu_dpud2_ipclkport_clk_s2", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SYSMMU_DPUD2_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DPU_DMA_IPCLKPORT_PCLKM, "gout_blk_dpu_uid_ad_apb_dpu_dma_ipclkport_pclkm", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_AD_APB_DPU_DMA_IPCLKPORT_PCLKM, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_ACLK, "gout_blk_dpu_uid_ssmt_dpu0_ipclkport_aclk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_ACLK, "gout_blk_dpu_uid_ssmt_dpu1_ipclkport_aclk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_ACLK, "gout_blk_dpu_uid_ssmt_dpu2_ipclkport_aclk", "mout_clkcmu_dpu_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_GPC_DPU_IPCLKPORT_PCLK, "gout_blk_dpu_uid_gpc_dpu_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_GPC_DPU_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ssmt_dpu0_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ssmt_dpu1_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ssmt_dpu2_ipclkport_pclk", "dout_clk_dpu_nocp",
	     CLK_CON_GAT_GOUT_BLK_DPU_UID_SSMT_DPU2_IPCLKPORT_PCLK, 21, 0, 0),
};

static const struct samsung_cmu_info dpu_cmu_info __initconst = {
	.mux_clks		= dpu_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(dpu_mux_clks),
	.div_clks		= dpu_div_clks,
	.nr_div_clks		= ARRAY_SIZE(dpu_div_clks),
	.gate_clks		= dpu_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(dpu_gate_clks),
	.nr_clk_ids		= CLKS_NR_DPU,
	.clk_regs		= dpu_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(dpu_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_memclk_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_memclk_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.memclk_offset		= GS201_MEMCLK_OFFSET,
	.option_offset		= DPU_CMU_DPU_CONTROLLER_OPTION,
};

/* ---- CMU_DISP ---------------------------------------------------------- */

/* Register Offset definitions for CMU_DISP (0x1c200000) */
#define DISP_CMU_DISP_CONTROLLER_OPTION 0x0800
#define PLL_CON0_MUX_CLKCMU_DISP_NOC_USER                                           0x0600
#define CLK_CON_DIV_DIV_CLK_DISP_NOCP                                               0x1804
#define CLK_CON_GAT_CLK_BLK_DISP_UID_DISP_CMU_DISP_IPCLKPORT_PCLK                   0x2000
#define CLK_CON_GAT_CLK_BLK_DISP_UID_SLH_AXI_MI_P_DISP_IPCLKPORT_I_CLK              0x200c
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_AD_APB_DECON_MAIN_IPCLKPORT_PCLKM             0x2010
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_DPUB_IPCLKPORT_ACLK_DECON                     0x2014
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_D_TZPC_DISP_IPCLKPORT_PCLK                    0x2018
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_GPC_DISP_IPCLKPORT_PCLK                       0x201c
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCD_IPCLKPORT_CLK          0x2020
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCP_IPCLKPORT_CLK          0x2024
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_OSCCLK_IPCLKPORT_CLK        0x2028
#define CLK_CON_GAT_GOUT_BLK_DISP_UID_SYSREG_DISP_IPCLKPORT_PCLK                    0x202c

#define QCH_CON_DISP_CMU_DISP_QCH                                                       0x3008
#define QCH_CON_DPUB_QCH                                                                0x300c
#define QCH_CON_D_TZPC_DISP_QCH                                                         0x3010
#define QCH_CON_GPC_DISP_QCH                                                            0x3014
#define QCH_CON_SLH_AXI_MI_P_DISP_QCH                                                   0x301c
#define QCH_CON_SYSREG_DISP_QCH                                                         0x3020

static const unsigned long disp_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_DISP_NOC_USER,
	CLK_CON_DIV_DIV_CLK_DISP_NOCP,
	CLK_CON_GAT_CLK_BLK_DISP_UID_DISP_CMU_DISP_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_DISP_UID_SLH_AXI_MI_P_DISP_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_AD_APB_DECON_MAIN_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_DPUB_IPCLKPORT_ACLK_DECON,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_D_TZPC_DISP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_GPC_DISP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCD_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_DISP_UID_SYSREG_DISP_IPCLKPORT_PCLK,
	DISP_CMU_DISP_CONTROLLER_OPTION,
	QCH_CON_DISP_CMU_DISP_QCH,
	QCH_CON_DPUB_QCH,
	QCH_CON_D_TZPC_DISP_QCH,
	QCH_CON_GPC_DISP_QCH,
	QCH_CON_SLH_AXI_MI_P_DISP_QCH,
	QCH_CON_SYSREG_DISP_QCH,
};

/* List of parent clocks for Muxes in CMU_DISP */
PNAME(mout_clkcmu_disp_noc_user_p) = { "oscclk", "clkcmu_disp_noc" };

static const struct samsung_mux_clock disp_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_DISP_NOC_USER, "mout_clkcmu_disp_noc_user", mout_clkcmu_disp_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_DISP_NOC_USER, 4, 1),
};

static const struct samsung_div_clock disp_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_DISP_NOCP, "dout_clk_disp_nocp", "mout_clkcmu_disp_noc_user",
	    CLK_CON_DIV_DIV_CLK_DISP_NOCP, 0, 3),
};

static const struct samsung_gate_clock disp_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_DISP_UID_DISP_CMU_DISP_IPCLKPORT_PCLK, "clk_blk_disp_uid_disp_cmu_disp_ipclkport_pclk", "dout_clk_disp_nocp",
	     CLK_CON_GAT_CLK_BLK_DISP_UID_DISP_CMU_DISP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_AD_APB_DECON_MAIN_IPCLKPORT_PCLKM, "gout_blk_disp_uid_ad_apb_decon_main_ipclkport_pclkm", "mout_clkcmu_disp_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_AD_APB_DECON_MAIN_IPCLKPORT_PCLKM, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_OSCCLK_IPCLKPORT_CLK, "gout_blk_disp_uid_rstnsync_clk_disp_oscclk_ipclkport_clk", "oscclk",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_OSCCLK_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCD_IPCLKPORT_CLK, "gout_blk_disp_uid_rstnsync_clk_disp_nocd_ipclkport_clk", "mout_clkcmu_disp_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCD_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_DPUB_IPCLKPORT_ACLK_DECON, "gout_blk_disp_uid_dpub_ipclkport_aclk_decon", "mout_clkcmu_disp_noc_user",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_DPUB_IPCLKPORT_ACLK_DECON, 21, 0, 0),
	GATE(CLK_CLK_BLK_DISP_UID_SLH_AXI_MI_P_DISP_IPCLKPORT_I_CLK, "clk_blk_disp_uid_slh_axi_mi_p_disp_ipclkport_i_clk", "dout_clk_disp_nocp",
	     CLK_CON_GAT_CLK_BLK_DISP_UID_SLH_AXI_MI_P_DISP_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_D_TZPC_DISP_IPCLKPORT_PCLK, "gout_blk_disp_uid_d_tzpc_disp_ipclkport_pclk", "dout_clk_disp_nocp",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_D_TZPC_DISP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_GPC_DISP_IPCLKPORT_PCLK, "gout_blk_disp_uid_gpc_disp_ipclkport_pclk", "dout_clk_disp_nocp",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_GPC_DISP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCP_IPCLKPORT_CLK, "gout_blk_disp_uid_rstnsync_clk_disp_nocp_ipclkport_clk", "dout_clk_disp_nocp",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_RSTNSYNC_CLK_DISP_NOCP_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_DISP_UID_SYSREG_DISP_IPCLKPORT_PCLK, "gout_blk_disp_uid_sysreg_disp_ipclkport_pclk", "dout_clk_disp_nocp",
	     CLK_CON_GAT_GOUT_BLK_DISP_UID_SYSREG_DISP_IPCLKPORT_PCLK, 21, 0, 0),
};

static const struct samsung_cmu_info disp_cmu_info __initconst = {
	.mux_clks		= disp_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(disp_mux_clks),
	.div_clks		= disp_div_clks,
	.nr_div_clks		= ARRAY_SIZE(disp_div_clks),
	.gate_clks		= disp_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(disp_gate_clks),
	.nr_clk_ids		= CLKS_NR_DISP,
	.clk_regs		= disp_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(disp_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.option_offset		= DISP_CMU_DISP_CONTROLLER_OPTION,
};

/* ---- CMU_PERIC0 -------------------------------------------------------- */

/* Register Offset definitions for CMU_PERIC0 (0x10800000) */
#define PERIC0_CMU_PERIC0_CONTROLLER_OPTION 0x0800
#define PLL_CON0_MUX_CLKCMU_PERIC0_NOC_USER                                                0x0600
#define PLL_CON0_MUX_CLKCMU_PERIC0_I3C_USER                                                0x0610
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI0_UART_USER                                          0x0620
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI14_USI_USER                                          0x0640
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI1_USI_USER                                           0x0650
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI2_USI_USER                                           0x0660
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI3_USI_USER                                           0x0670
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI4_USI_USER                                           0x0680
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI5_USI_USER                                           0x0690
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI6_USI_USER                                           0x06a0
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI7_USI_USER                                           0x06b0
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI8_USI_USER                                           0x06c0
#define CLK_CON_DIV_DIV_CLK_PERIC0_I3C                                                     0x1800
#define CLK_CON_DIV_DIV_CLK_PERIC0_NOCP_LH                                                 0x1804
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI0_UART                                               0x1808
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI14_USI                                               0x180c
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI1_USI                                                0x1810
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI2_USI                                                0x1814
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI3_USI                                                0x1818
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI4_USI                                                0x181c
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI5_USI                                                0x1820
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI6_USI                                                0x1824
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI7_USI                                                0x1828
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI8_USI                                                0x182c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_PCLK                               0x2004
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_SCLK                               0x2008
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_PCLK                               0x200c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_SCLK                               0x2010
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_PCLK                               0x2014
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_SCLK                               0x2018
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_PCLK                               0x201c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_SCLK                               0x2020
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_PCLK                               0x2024
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_SCLK                               0x2028
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_PCLK                               0x202c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_SCLK                               0x2030
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_PCLK                               0x2034
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_SCLK                               0x2038
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_PCLK                               0x203c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_SCLK                               0x2040
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_LH_AXI_SI_P_PERIC0_CU_IPCLKPORT_I_CLK               0x2044
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK                    0x2048
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_LH_IPCLKPORT_CLK           0x204c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK            0x2050
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_SLH_AXI_MI_P_PERIC0_IPCLKPORT_I_CLK                 0x2054
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_IPCLK                           0x2058
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_PCLK                            0x205c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_IPCLK                           0x2060
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_PCLK                            0x2064
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_IPCLK                            0x2068
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_PCLK                             0x206c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_IPCLK                            0x2070
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_PCLK                             0x2074
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_IPCLK                            0x2078
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_PCLK                             0x207c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_IPCLK                            0x2080
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_PCLK                             0x2084
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_IPCLK                            0x2088
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_PCLK                             0x208c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_IPCLK                            0x2090
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_PCLK                             0x2094
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_IPCLK                            0x2098
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_PCLK                             0x209c
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_IPCLK                            0x20a0
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_PCLK                             0x20a4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK                       0x20a8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPC_PERIC0_IPCLKPORT_PCLK                          0x20ac
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK                         0x20b0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_LH_AXI_MI_P_PERIC0_CU_IPCLKPORT_I_CLK              0x20b4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_I3C_IPCLKPORT_CLK              0x20b8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_IPCLKPORT_CLK             0x20bc
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI0_UART_IPCLKPORT_CLK        0x20c0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK        0x20c4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI1_USI_IPCLKPORT_CLK         0x20c8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI2_USI_IPCLKPORT_CLK         0x20cc
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI3_USI_IPCLKPORT_CLK         0x20d0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI4_USI_IPCLKPORT_CLK         0x20d4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI5_USI_IPCLKPORT_CLK         0x20d8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI6_USI_IPCLKPORT_CLK         0x20dc
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI7_USI_IPCLKPORT_CLK         0x20e0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI8_USI_IPCLKPORT_CLK         0x20e4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK                       0x20e8

static const unsigned long peric0_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_PERIC0_NOC_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_I3C_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI0_UART_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI14_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI1_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI2_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI3_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI4_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI5_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI6_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI7_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI8_USI_USER,
	CLK_CON_DIV_DIV_CLK_PERIC0_I3C,
	CLK_CON_DIV_DIV_CLK_PERIC0_NOCP_LH,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI0_UART,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI14_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI1_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI2_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI3_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI4_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI5_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI6_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI7_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI8_USI,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_LH_AXI_SI_P_PERIC0_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_SLH_AXI_MI_P_PERIC0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPC_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_LH_AXI_MI_P_PERIC0_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_I3C_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI0_UART_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI1_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI2_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI3_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI4_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI5_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI6_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI7_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI8_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK,
};

/* List of parent clocks for Muxes in CMU_PERIC0 */
PNAME(mout_clkcmu_peric0_noc_user_p) = { "oscclk", "clkcmu_peric0_noc" };
PNAME(mout_clkcmu_peric0_usi6_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi3_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi4_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi5_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi14_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_i3c_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi7_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi8_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi1_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi0_uart_user_p) = { "oscclk", "clkcmu_peric0_ip" };
PNAME(mout_clkcmu_peric0_usi2_usi_user_p) = { "oscclk", "clkcmu_peric0_ip" };

static const struct samsung_mux_clock peric0_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_PERIC0_NOC_USER, "mout_clkcmu_peric0_noc_user", mout_clkcmu_peric0_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_NOC_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI6_USI_USER, "mout_clkcmu_peric0_usi6_usi_user", mout_clkcmu_peric0_usi6_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI6_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI3_USI_USER, "mout_clkcmu_peric0_usi3_usi_user", mout_clkcmu_peric0_usi3_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI3_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI4_USI_USER, "mout_clkcmu_peric0_usi4_usi_user", mout_clkcmu_peric0_usi4_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI4_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI5_USI_USER, "mout_clkcmu_peric0_usi5_usi_user", mout_clkcmu_peric0_usi5_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI5_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI14_USI_USER, "mout_clkcmu_peric0_usi14_usi_user", mout_clkcmu_peric0_usi14_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI14_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_I3C_USER, "mout_clkcmu_peric0_i3c_user", mout_clkcmu_peric0_i3c_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_I3C_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI7_USI_USER, "mout_clkcmu_peric0_usi7_usi_user", mout_clkcmu_peric0_usi7_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI7_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI8_USI_USER, "mout_clkcmu_peric0_usi8_usi_user", mout_clkcmu_peric0_usi8_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI8_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI1_USI_USER, "mout_clkcmu_peric0_usi1_usi_user", mout_clkcmu_peric0_usi1_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI1_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI0_UART_USER, "mout_clkcmu_peric0_usi0_uart_user", mout_clkcmu_peric0_usi0_uart_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI0_UART_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC0_USI2_USI_USER, "mout_clkcmu_peric0_usi2_usi_user", mout_clkcmu_peric0_usi2_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC0_USI2_USI_USER, 4, 1),
};

static const struct samsung_div_clock peric0_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_PERIC0_USI6_USI, "dout_clk_peric0_usi6_usi", "mout_clkcmu_peric0_usi6_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI6_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI3_USI, "dout_clk_peric0_usi3_usi", "mout_clkcmu_peric0_usi3_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI3_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI4_USI, "dout_clk_peric0_usi4_usi", "mout_clkcmu_peric0_usi4_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI4_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI5_USI, "dout_clk_peric0_usi5_usi", "mout_clkcmu_peric0_usi5_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI5_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI14_USI, "dout_clk_peric0_usi14_usi", "mout_clkcmu_peric0_usi14_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI14_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_I3C, "dout_clk_peric0_i3c", "mout_clkcmu_peric0_i3c_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_I3C, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI7_USI, "dout_clk_peric0_usi7_usi", "mout_clkcmu_peric0_usi7_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI7_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI8_USI, "dout_clk_peric0_usi8_usi", "mout_clkcmu_peric0_usi8_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI8_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI1_USI, "dout_clk_peric0_usi1_usi", "mout_clkcmu_peric0_usi1_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI1_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI0_UART, "dout_clk_peric0_usi0_uart", "mout_clkcmu_peric0_usi0_uart_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI0_UART, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_USI2_USI, "dout_clk_peric0_usi2_usi", "mout_clkcmu_peric0_usi2_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI2_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC0_NOCP_LH, "dout_clk_peric0_nocp_lh", "mout_clkcmu_peric0_noc_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_NOCP_LH, 0, 3),
};

static const struct samsung_gate_clock peric0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK, "gout_blk_peric0_uid_gpio_peric0_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK, "gout_blk_peric0_uid_sysreg_peric0_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK, 21, 0, 0),
	/* Gating this clock hangs the system on gs101. Mark it as critical. */
	GATE(CLK_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK, "clk_blk_peric0_uid_peric0_cmu_peric0_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK, 21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_nocp_ipclkport_clk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK, "clk_blk_peric0_uid_rstnsync_clk_peric0_oscclk_ipclkport_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_I3C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_i3c_ipclkport_clk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_I3C_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI3_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi3_usi_ipclkport_clk", "dout_clk_peric0_usi3_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI3_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI4_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi4_usi_ipclkport_clk", "dout_clk_peric0_usi4_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI4_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI5_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi5_usi_ipclkport_clk", "dout_clk_peric0_usi5_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI5_USI_IPCLKPORT_CLK, 21, 0, 0),
	/* Gating this clock hangs the system on gs101. Mark it as critical. */
	GATE(CLK_GOUT_BLK_PERIC0_UID_LH_AXI_MI_P_PERIC0_CU_IPCLKPORT_I_CLK, "gout_blk_peric0_uid_lh_axi_mi_p_peric0_cu_ipclkport_i_clk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_LH_AXI_MI_P_PERIC0_CU_IPCLKPORT_I_CLK, 21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI1_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi1_usi_ipclkport_clk", "dout_clk_peric0_usi1_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI1_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI0_UART_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi0_uart_ipclkport_clk", "dout_clk_peric0_usi0_uart",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI0_UART_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK, "gout_blk_peric0_uid_d_tzpc_peric0_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI2_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi2_usi_ipclkport_clk", "dout_clk_peric0_usi2_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI2_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI6_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi6_usi_ipclkport_clk", "dout_clk_peric0_usi6_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI6_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI7_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi7_usi_ipclkport_clk", "dout_clk_peric0_usi7_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI7_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI8_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi8_usi_ipclkport_clk", "dout_clk_peric0_usi8_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI8_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi14_usi_ipclkport_clk", "dout_clk_peric0_usi14_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_GPC_PERIC0_IPCLKPORT_PCLK, "gout_blk_peric0_uid_gpc_peric0_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPC_PERIC0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi1_usi_ipclkport_ipclk", "dout_clk_peric0_usi1_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi1_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI1_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi2_usi_ipclkport_ipclk", "dout_clk_peric0_usi2_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi2_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI2_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi3_usi_ipclkport_ipclk", "dout_clk_peric0_usi3_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi3_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI3_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi4_usi_ipclkport_ipclk", "dout_clk_peric0_usi4_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi4_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI4_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi5_usi_ipclkport_ipclk", "dout_clk_peric0_usi5_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi5_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI5_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi6_usi_ipclkport_ipclk", "dout_clk_peric0_usi6_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi6_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI6_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi7_usi_ipclkport_ipclk", "dout_clk_peric0_usi7_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi7_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI7_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi8_usi_ipclkport_ipclk", "dout_clk_peric0_usi8_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi8_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI8_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c1_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c1_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C1_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c2_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c2_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C2_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c3_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c3_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C3_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c4_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c4_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C4_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c5_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c5_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C5_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c6_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c6_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C6_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c7_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c7_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C7_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_SCLK, "clk_blk_peric0_uid_i3c8_ipclkport_i_sclk", "dout_clk_peric0_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_PCLK, "clk_blk_peric0_uid_i3c8_ipclkport_i_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_I3C8_IPCLKPORT_I_PCLK, 21, 0, 0),
	/* Critical on gs101, where gating it hangs the system (UART console). */
	GATE(CLK_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi0_uart_ipclkport_ipclk", "dout_clk_peric0_usi0_uart",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_IPCLK, 21, CLK_IS_CRITICAL, 0),
	/* Critical on gs101, where gating it hangs the system (UART console). */
	GATE(CLK_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi0_uart_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI0_UART_IPCLKPORT_PCLK, 21, CLK_IS_CRITICAL, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_IPCLK, "clk_blk_peric0_uid_usi14_usi_ipclkport_ipclk", "dout_clk_peric0_usi14_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_PCLK, "clk_blk_peric0_uid_usi14_usi_ipclkport_pclk", "mout_clkcmu_peric0_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_PCLK, 21, 0, 0),
	/* Gating this clock hangs the system on gs101. Mark it as critical. */
	GATE(CLK_CLK_BLK_PERIC0_UID_SLH_AXI_MI_P_PERIC0_IPCLKPORT_I_CLK, "clk_blk_peric0_uid_slh_axi_mi_p_peric0_ipclkport_i_clk", "dout_clk_peric0_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_SLH_AXI_MI_P_PERIC0_IPCLKPORT_I_CLK, 21, CLK_IS_CRITICAL, 0),
	/* Gating this clock hangs the system on gs101. Mark it as critical. */
	GATE(CLK_CLK_BLK_PERIC0_UID_LH_AXI_SI_P_PERIC0_CU_IPCLKPORT_I_CLK, "clk_blk_peric0_uid_lh_axi_si_p_peric0_cu_ipclkport_i_clk", "dout_clk_peric0_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_LH_AXI_SI_P_PERIC0_CU_IPCLKPORT_I_CLK, 21, CLK_IS_CRITICAL, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_LH_IPCLKPORT_CLK, "clk_blk_peric0_uid_rstnsync_clk_peric0_nocp_lh_ipclkport_clk", "dout_clk_peric0_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_NOCP_LH_IPCLKPORT_CLK, 21, 0, 0),
};

static const struct samsung_cmu_info peric0_cmu_info __initconst = {
	.mux_clks		= peric0_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(peric0_mux_clks),
	.div_clks		= peric0_div_clks,
	.nr_div_clks		= ARRAY_SIZE(peric0_div_clks),
	.gate_clks		= peric0_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(peric0_gate_clks),
	.nr_clk_ids		= CLKS_NR_PERIC0,
	.clk_regs		= peric0_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(peric0_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.option_offset		= PERIC0_CMU_PERIC0_CONTROLLER_OPTION,
};

static void __init gs201_cmu_peric0_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &peric0_cmu_info);
}

CLK_OF_DECLARE(gs201_cmu_peric0, "google,gs201-cmu-peric0",
	       gs201_cmu_peric0_init);

/* ---- CMU_PERIC1 -------------------------------------------------------- */

/* Register Offset definitions for CMU_PERIC1 (0x10c00000) */
#define PERIC1_CMU_PERIC1_CONTROLLER_OPTION 0x0800
#define PLL_CON0_MUX_CLKCMU_PERIC1_I3C_USER                                                0x0600
#define PLL_CON0_MUX_CLKCMU_PERIC1_NOC_USER                                                0x0610
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI0_USI_USER                                           0x0620
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI10_USI_USER                                          0x0630
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI11_USI_USER                                          0x0640
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI12_USI_USER                                          0x0650
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI13_USI_USER                                          0x0660
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI15_USI_USER                                          0x0670
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI16_USI_USER                                          0x0680
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI9_USI_USER                                           0x0690
#define CLK_CON_DIV_DIV_CLK_PERIC1_I3C                                                     0x1800
#define CLK_CON_DIV_DIV_CLK_PERIC1_NOCP_LH                                                 0x1804
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI0_USI                                                0x1808
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI10_USI                                               0x180c
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI11_USI                                               0x1810
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI12_USI                                               0x1814
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI13_USI                                               0x1818
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI15_USI                                               0x181c
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI16_USI                                               0x1820
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI9_USI                                                0x1824
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_PCLK                               0x2004
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_SCLK                               0x2008
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_LH_AXI_SI_P_PERIC1_CU_IPCLKPORT_I_CLK               0x200c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK                    0x2010
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_PWM_IPCLKPORT_I_PCLK_S0                             0x2014
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I3C_IPCLKPORT_CLK               0x2018
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_LH_IPCLKPORT_CLK           0x201c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK            0x2020
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI15_USI_IPCLKPORT_CLK         0x2024
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK         0x2028
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_SLH_AXI_MI_P_PERIC1_IPCLKPORT_I_CLK                 0x202c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_IPCLK                            0x2030
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_PCLK                             0x2034
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_IPCLK                           0x2038
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_PCLK                            0x203c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_IPCLK                           0x2040
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_PCLK                            0x2044
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_IPCLK                           0x2048
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_PCLK                            0x204c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_IPCLK                           0x2050
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_PCLK                            0x2054
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_IPCLK                           0x2058
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_PCLK                            0x205c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_IPCLK                           0x2060
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_PCLK                            0x2064
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_IPCLK                            0x2068
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_PCLK                             0x206c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK                       0x2070
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPC_PERIC1_IPCLKPORT_PCLK                          0x2074
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK                         0x2078
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LH_AXI_MI_P_PERIC1_CU_IPCLKPORT_I_CLK              0x207c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_IPCLKPORT_CLK             0x2080
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI0_USI_IPCLKPORT_CLK         0x2084
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK        0x2088
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK        0x208c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK        0x2090
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI13_USI_IPCLKPORT_CLK        0x2094
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI9_USI_IPCLKPORT_CLK         0x2098
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK                       0x209c

static const unsigned long peric1_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_PERIC1_I3C_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_NOC_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI0_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI10_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI11_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI12_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI13_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI15_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI16_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI9_USI_USER,
	CLK_CON_DIV_DIV_CLK_PERIC1_I3C,
	CLK_CON_DIV_DIV_CLK_PERIC1_NOCP_LH,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI0_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI10_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI11_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI12_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI13_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI15_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI16_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI9_USI,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_LH_AXI_SI_P_PERIC1_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_PWM_IPCLKPORT_I_PCLK_S0,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I3C_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI15_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_SLH_AXI_MI_P_PERIC1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPC_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LH_AXI_MI_P_PERIC1_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI0_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI13_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI9_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK,
};

/* List of parent clocks for Muxes in CMU_PERIC1 */
PNAME(mout_clkcmu_peric1_noc_user_p) = { "oscclk", "clkcmu_peric1_noc" };
PNAME(mout_clkcmu_peric1_usi11_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi12_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi0_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_i3c_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi9_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi10_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi13_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi15_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };
PNAME(mout_clkcmu_peric1_usi16_usi_user_p) = { "oscclk", "clkcmu_peric1_ip" };

static const struct samsung_mux_clock peric1_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_PERIC1_NOC_USER, "mout_clkcmu_peric1_noc_user", mout_clkcmu_peric1_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_NOC_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI11_USI_USER, "mout_clkcmu_peric1_usi11_usi_user", mout_clkcmu_peric1_usi11_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI11_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI12_USI_USER, "mout_clkcmu_peric1_usi12_usi_user", mout_clkcmu_peric1_usi12_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI12_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI0_USI_USER, "mout_clkcmu_peric1_usi0_usi_user", mout_clkcmu_peric1_usi0_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI0_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_I3C_USER, "mout_clkcmu_peric1_i3c_user", mout_clkcmu_peric1_i3c_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_I3C_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI9_USI_USER, "mout_clkcmu_peric1_usi9_usi_user", mout_clkcmu_peric1_usi9_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI9_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI10_USI_USER, "mout_clkcmu_peric1_usi10_usi_user", mout_clkcmu_peric1_usi10_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI10_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI13_USI_USER, "mout_clkcmu_peric1_usi13_usi_user", mout_clkcmu_peric1_usi13_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI13_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI15_USI_USER, "mout_clkcmu_peric1_usi15_usi_user", mout_clkcmu_peric1_usi15_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI15_USI_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_PERIC1_USI16_USI_USER, "mout_clkcmu_peric1_usi16_usi_user", mout_clkcmu_peric1_usi16_usi_user_p,
	    PLL_CON0_MUX_CLKCMU_PERIC1_USI16_USI_USER, 4, 1),
};

static const struct samsung_div_clock peric1_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_PERIC1_USI11_USI, "dout_clk_peric1_usi11_usi", "mout_clkcmu_peric1_usi11_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI11_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_I3C, "dout_clk_peric1_i3c", "mout_clkcmu_peric1_i3c_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_I3C, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_USI12_USI, "dout_clk_peric1_usi12_usi", "mout_clkcmu_peric1_usi12_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI12_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_USI0_USI, "dout_clk_peric1_usi0_usi", "mout_clkcmu_peric1_usi0_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI0_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_USI9_USI, "dout_clk_peric1_usi9_usi", "mout_clkcmu_peric1_usi9_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI9_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_USI10_USI, "dout_clk_peric1_usi10_usi", "mout_clkcmu_peric1_usi10_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI10_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_USI13_USI, "dout_clk_peric1_usi13_usi", "mout_clkcmu_peric1_usi13_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI13_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_NOCP_LH, "dout_clk_peric1_nocp_lh", "mout_clkcmu_peric1_noc_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_NOCP_LH, 0, 3),
	DIV(CLK_DOUT_CLK_PERIC1_USI15_USI, "dout_clk_peric1_usi15_usi", "mout_clkcmu_peric1_usi15_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI15_USI, 0, 4),
	DIV(CLK_DOUT_CLK_PERIC1_USI16_USI, "dout_clk_peric1_usi16_usi", "mout_clkcmu_peric1_usi16_usi_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI16_USI, 0, 4),
};

static const struct samsung_gate_clock peric1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_gpio_peric1_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_sysreg_peric1_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK, "clk_blk_peric1_uid_peric1_cmu_peric1_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_nocp_ipclkport_clk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_oscclk_ipclkport_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi11_usi_ipclkport_clk", "dout_clk_peric1_usi11_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi12_usi_ipclkport_clk", "dout_clk_peric1_usi12_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I3C_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_i3c_ipclkport_clk", "dout_clk_peric1_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I3C_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_LH_AXI_MI_P_PERIC1_CU_IPCLKPORT_I_CLK, "gout_blk_peric1_uid_lh_axi_mi_p_peric1_cu_ipclkport_i_clk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LH_AXI_MI_P_PERIC1_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI0_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi0_usi_ipclkport_clk", "dout_clk_peric1_usi0_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI0_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_d_tzpc_peric1_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI9_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi9_usi_ipclkport_clk", "dout_clk_peric1_usi9_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI9_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi10_usi_ipclkport_clk", "dout_clk_peric1_usi10_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_GPC_PERIC1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_gpc_peric1_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPC_PERIC1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI13_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi13_usi_ipclkport_clk", "dout_clk_peric1_usi13_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI13_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi0_usi_ipclkport_ipclk", "dout_clk_peric1_usi0_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi0_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI0_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi9_usi_ipclkport_ipclk", "dout_clk_peric1_usi9_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi9_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI9_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi10_usi_ipclkport_ipclk", "dout_clk_peric1_usi10_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi10_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi11_usi_ipclkport_ipclk", "dout_clk_peric1_usi11_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi11_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi12_usi_ipclkport_ipclk", "dout_clk_peric1_usi12_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi12_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI12_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi13_usi_ipclkport_ipclk", "dout_clk_peric1_usi13_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi13_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI13_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_SCLK, "clk_blk_peric1_uid_i3c0_ipclkport_i_sclk", "dout_clk_peric1_i3c",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_PCLK, "clk_blk_peric1_uid_i3c0_ipclkport_i_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_I3C0_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_PWM_IPCLKPORT_I_PCLK_S0, "clk_blk_peric1_uid_pwm_ipclkport_i_pclk_s0", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_PWM_IPCLKPORT_I_PCLK_S0, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_SLH_AXI_MI_P_PERIC1_IPCLKPORT_I_CLK, "clk_blk_peric1_uid_slh_axi_mi_p_peric1_ipclkport_i_clk", "dout_clk_peric1_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_SLH_AXI_MI_P_PERIC1_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_LH_AXI_SI_P_PERIC1_CU_IPCLKPORT_I_CLK, "clk_blk_peric1_uid_lh_axi_si_p_peric1_cu_ipclkport_i_clk", "dout_clk_peric1_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_LH_AXI_SI_P_PERIC1_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_LH_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_nocp_lh_ipclkport_clk", "dout_clk_peric1_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_NOCP_LH_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi15_usi_ipclkport_ipclk", "dout_clk_peric1_usi15_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi15_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI15_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_IPCLK, "clk_blk_peric1_uid_usi16_usi_ipclkport_ipclk", "dout_clk_peric1_usi16_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_IPCLK, 21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_PCLK, "clk_blk_peric1_uid_usi16_usi_ipclkport_pclk", "mout_clkcmu_peric1_noc_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_USI16_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI15_USI_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_usi15_usi_ipclkport_clk", "dout_clk_peric1_usi15_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI15_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_usi16_usi_ipclkport_clk", "dout_clk_peric1_usi16_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK, 21, 0, 0),
};

static const struct samsung_cmu_info peric1_cmu_info __initconst = {
	.mux_clks		= peric1_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(peric1_mux_clks),
	.div_clks		= peric1_div_clks,
	.nr_div_clks		= ARRAY_SIZE(peric1_div_clks),
	.gate_clks		= peric1_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(peric1_gate_clks),
	.nr_clk_ids		= CLKS_NR_PERIC1,
	.clk_regs		= peric1_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(peric1_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.option_offset		= PERIC1_CMU_PERIC1_CONTROLLER_OPTION,
};

static void __init gs201_cmu_peric1_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &peric1_cmu_info);
}

CLK_OF_DECLARE(gs201_cmu_peric1, "google,gs201-cmu-peric1",
	       gs201_cmu_peric1_init);

/* ---- CMU_HSI0 ---------------------------------------------------------- */

/* Register Offset definitions for CMU_HSI0 (0x11000000) */
#define HSI0_CMU_HSI0_CONTROLLER_OPTION 0x0800
#define PLL_LOCKTIME_PLL_USB                                                             0x0004
#define PLL_CON0_PLL_USB                                                                 0x0140
#define PLL_CON3_PLL_USB                                                                 0x014c
#define PLL_CON0_MUX_CLKCMU_HSI0_ALT_USER                                                0x0600
#define PLL_CON0_MUX_CLKCMU_HSI0_NOC_USER                                                0x0610
#define PLL_CON0_MUX_CLKCMU_HSI0_DPGTC_USER                                              0x0620
#define PLL_CON0_MUX_CLKCMU_HSI0_TCXO_USER                                               0x0630
#define PLL_CON0_MUX_CLKCMU_HSI0_USB20_USER                                              0x0640
#define PLL_CON0_MUX_CLKCMU_HSI0_USB31DRD_USER                                           0x0650
#define PLL_CON0_MUX_CLKCMU_HSI0_USPDPDBG_USER                                           0x0660
#define CLK_CON_MUX_MUX_CLK_HSI0_NOC                                                     0x1000
#define CLK_CON_MUX_MUX_CLK_HSI0_USB20_REF                                               0x1004
#define CLK_CON_MUX_MUX_CLK_HSI0_USB31DRD                                                0x1008
#define CLK_CON_DIV_DIV_CLK_HSI0_NOC_LH                                                  0x1800
#define CLK_CON_DIV_DIV_CLK_HSI0_USB                                                     0x1804
#define CLK_CON_DIV_DIV_CLK_HSI0_USB31DRD                                                0x1808
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK                        0x2000
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK            0x2004
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_LP1_AOC_CU_IPCLKPORT_I_CLK                0x2008
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_P_HSI0_CU_IPCLKPORT_I_CLK                 0x200c
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK            0x2010
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_LP1_AOC_CU_IPCLKPORT_I_CLK                0x2014
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_P_HSI0_CU_IPCLKPORT_I_CLK                 0x2018
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_LH_IPCLKPORT_CLK              0x201c
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_LG_ETR_HSI0_IPCLKPORT_I_CLK              0x2020
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_LP1_AOC_IPCLKPORT_I_CLK                  0x2024
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_P_HSI0_IPCLKPORT_I_CLK                   0x2028
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S1                         0x202c
#define CLK_CON_GAT_CLK_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_SUSPEND_CLK_26        0x2030
#define CLK_CON_GAT_CLK_HSI0_ALT                                                         0x2034
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK                     0x2038
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK                           0x203c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK                         0x2040
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_ACLK                           0x2044
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_PCLK                           0x2048
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_GPC_HSI0_IPCLKPORT_PCLK                            0x204c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_LH_ACEL_SI_D_HSI0_IPCLKPORT_I_CLK                  0x2050
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_LH_AXI_SI_LD_HSI0_AOC_IPCLKPORT_I_CLK              0x2054
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_ACLK                       0x2058
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_PCLK                       0x205c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_ACLK                    0x2060
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_PCLK                    0x2064
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_IPCLKPORT_CLK                0x2068
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_ACLK                            0x206c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_PCLK                            0x2070
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2                        0x2074
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK                         0x2078
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_ACLK                      0x207c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_PCLK                      0x2080
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_ACLK                      0x2084
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_PCLK                      0x2088
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL                    0x208c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY                   0x2090
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB20_PHY_REFCLK_26           0x2094
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40           0x2098
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL          0x209c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK         0x20a0
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK                0x20a4
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_I_ACLK                 0x20a8
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_UDBG_I_APB_PCLK        0x20ac
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D0_HSI0_IPCLKPORT_ACLK                         0x20b0
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D1_HSI0_IPCLKPORT_ACLK                         0x20b4
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_P_HSI0_IPCLKPORT_ACLK                          0x20b8

static const struct samsung_pll_clock hsi0_pll_clks[] __initconst = {
	PLL(pll_0518x, CLK_FOUT_USB_PLL, "fout_usb_pll", "oscclk",
	    PLL_LOCKTIME_PLL_USB, PLL_CON3_PLL_USB,
	    NULL),
};

static const unsigned long hsi0_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_USB,
	PLL_CON0_PLL_USB,
	PLL_CON3_PLL_USB,
	PLL_CON0_MUX_CLKCMU_HSI0_ALT_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_NOC_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_DPGTC_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_TCXO_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_USB20_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_USB31DRD_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_USPDPDBG_USER,
	CLK_CON_MUX_MUX_CLK_HSI0_NOC,
	CLK_CON_MUX_MUX_CLK_HSI0_USB20_REF,
	CLK_CON_MUX_MUX_CLK_HSI0_USB31DRD,
	CLK_CON_DIV_DIV_CLK_HSI0_NOC_LH,
	CLK_CON_DIV_DIV_CLK_HSI0_USB,
	CLK_CON_DIV_DIV_CLK_HSI0_USB31DRD,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_LP1_AOC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_P_HSI0_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_LP1_AOC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_P_HSI0_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_LG_ETR_HSI0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_LP1_AOC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_P_HSI0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S1,
	CLK_CON_GAT_CLK_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_SUSPEND_CLK_26,
	CLK_CON_GAT_CLK_HSI0_ALT,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_GPC_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_LH_ACEL_SI_D_HSI0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_LH_AXI_SI_LD_HSI0_AOC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB20_PHY_REFCLK_26,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_UDBG_I_APB_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D0_HSI0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D1_HSI0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_P_HSI0_IPCLKPORT_ACLK,
};

/* List of parent clocks for Muxes in CMU_HSI0 */
PNAME(mout_pll_usb_p) = { "oscclk", "fout_usb_pll" };
PNAME(mout_clk_hsi0_usb31drd_p) = { "dout_clk_hsi0_usb", "mout_clkcmu_hsi0_usb31drd_user", "dout_clk_hsi0_usb31drd", "oscclk" };
PNAME(mout_clk_hsi0_noc_p) = { "mout_clkcmu_hsi0_noc_user", "mout_clkcmu_hsi0_alt_user" };
PNAME(mout_clk_hsi0_usb20_ref_p) = { "dout_clk_hsi0_usb", "mout_clkcmu_hsi0_tcxo_user" };
PNAME(mout_clkcmu_hsi0_noc_user_p) = { "oscclk", "clkcmu_hsi0_noc" };
PNAME(mout_clkcmu_hsi0_usb31drd_user_p) = { "oscclk", "clkcmu_hsi0_usb31drd" };
PNAME(mout_clkcmu_hsi0_dpgtc_user_p) = { "oscclk", "clkcmu_hsi0_dpgtc" };
PNAME(mout_clkcmu_hsi0_uspdpdbg_user_p) = { "oscclk", "gout_clkcmu_hsi0_usbdpdbg" };
PNAME(mout_clkcmu_hsi0_alt_user_p) = { "oscclk", "clk_hsi0_alt" };
PNAME(mout_clkcmu_hsi0_usb20_user_p) = { "oscclk", "usb20phy_phy_clock" };
PNAME(mout_clkcmu_hsi0_tcxo_user_p) = { "oscclk", "tcxo_hsi1_hsi0" };

static const struct samsung_mux_clock hsi0_mux_clks[] __initconst = {
	MUX(CLK_MOUT_PLL_USB, "mout_pll_usb", mout_pll_usb_p,
	    PLL_CON0_PLL_USB, 4, 1),
	MUX(CLK_MOUT_CLK_HSI0_USB31DRD, "mout_clk_hsi0_usb31drd", mout_clk_hsi0_usb31drd_p,
	    CLK_CON_MUX_MUX_CLK_HSI0_USB31DRD, 0, 2),
	MUX(CLK_MOUT_CLK_HSI0_NOC, "mout_clk_hsi0_noc", mout_clk_hsi0_noc_p,
	    CLK_CON_MUX_MUX_CLK_HSI0_NOC, 0, 1),
	MUX(CLK_MOUT_CLK_HSI0_USB20_REF, "mout_clk_hsi0_usb20_ref", mout_clk_hsi0_usb20_ref_p,
	    CLK_CON_MUX_MUX_CLK_HSI0_USB20_REF, 0, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_NOC_USER, "mout_clkcmu_hsi0_noc_user", mout_clkcmu_hsi0_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_NOC_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_USB31DRD_USER, "mout_clkcmu_hsi0_usb31drd_user", mout_clkcmu_hsi0_usb31drd_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_USB31DRD_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_DPGTC_USER, "mout_clkcmu_hsi0_dpgtc_user", mout_clkcmu_hsi0_dpgtc_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_DPGTC_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_USPDPDBG_USER, "mout_clkcmu_hsi0_uspdpdbg_user", mout_clkcmu_hsi0_uspdpdbg_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_USPDPDBG_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_ALT_USER, "mout_clkcmu_hsi0_alt_user", mout_clkcmu_hsi0_alt_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_ALT_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_USB20_USER, "mout_clkcmu_hsi0_usb20_user", mout_clkcmu_hsi0_usb20_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_USB20_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI0_TCXO_USER, "mout_clkcmu_hsi0_tcxo_user", mout_clkcmu_hsi0_tcxo_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_TCXO_USER, 4, 1),
};

static const struct samsung_div_clock hsi0_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_HSI0_USB31DRD, "dout_clk_hsi0_usb31drd", "mout_clkcmu_hsi0_usb20_user",
	    CLK_CON_DIV_DIV_CLK_HSI0_USB31DRD, 0, 3),
	DIV(CLK_DOUT_CLK_HSI0_USB, "dout_clk_hsi0_usb", "fout_usb_pll",
	    CLK_CON_DIV_DIV_CLK_HSI0_USB, 0, 6),
	DIV(CLK_DOUT_CLK_HSI0_NOC_LH, "dout_clk_hsi0_noc_lh", "mout_clk_hsi0_noc",
	    CLK_CON_DIV_DIV_CLK_HSI0_NOC_LH, 0, 2),
};

static const struct samsung_gate_clock hsi0_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK, "clk_blk_hsi0_uid_hsi0_cmu_hsi0_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40, "gout_blk_hsi0_uid_usb31drd_ipclkport_i_usb31drd_ref_clk_40", "mout_clk_hsi0_usb31drd",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_IPCLKPORT_CLK, "gout_blk_hsi0_uid_rstnsync_clk_hsi0_noc_ipclkport_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK, "gout_blk_hsi0_uid_dp_link_ipclkport_i_dp_gtc_clk", "mout_clkcmu_hsi0_dpgtc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_XIU_D0_HSI0_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_xiu_d0_hsi0_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D0_HSI0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_ACLK, "gout_blk_hsi0_uid_etr_miu_ipclkport_i_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_ppmu_hsi0_nocl1b_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_ppmu_hsi0_nocl1b_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_NOCL1B_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_ppmu_hsi0_aoc_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_ppmu_hsi0_aoc_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_AOC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_LH_AXI_SI_LD_HSI0_AOC_IPCLKPORT_I_CLK, "gout_blk_hsi0_uid_lh_axi_si_ld_hsi0_aoc_ipclkport_i_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_LH_AXI_SI_LD_HSI0_AOC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_LH_ACEL_SI_D_HSI0_IPCLKPORT_I_CLK, "gout_blk_hsi0_uid_lh_acel_si_d_hsi0_ipclkport_i_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_LH_ACEL_SI_D_HSI0_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL, "gout_blk_hsi0_uid_usb31drd_ipclkport_i_usbdpphy_ref_soc_pll", "mout_clkcmu_hsi0_uspdpdbg_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_GPC_HSI0_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_gpc_hsi0_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_GPC_HSI0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_PCLK, "gout_blk_hsi0_uid_etr_miu_ipclkport_i_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_ETR_MIU_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_d_tzpc_hsi0_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK, "gout_blk_hsi0_uid_dp_link_ipclkport_i_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_ssmt_usb_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_ssmt_usb_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_SSMT_USB_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2, "gout_blk_hsi0_uid_sysmmu_usb_ipclkport_clk_s2", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_sysreg_hsi0_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL, "gout_blk_hsi0_uid_usb31drd_ipclkport_aclk_phyctrl", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK, "gout_blk_hsi0_uid_usb31drd_ipclkport_i_usbdpphy_scl_apb_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK, "gout_blk_hsi0_uid_usb31drd_ipclkport_i_usbpcs_apb_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY, "gout_blk_hsi0_uid_usb31drd_ipclkport_bus_clk_early", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_XIU_P_HSI0_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_xiu_p_hsi0_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_P_HSI0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB20_PHY_REFCLK_26, "gout_blk_hsi0_uid_usb31drd_ipclkport_i_usb20_phy_refclk_26", "mout_clk_hsi0_usb20_ref",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB20_PHY_REFCLK_26, 21, 0, 0),
	GATE(CLK_CLK_HSI0_ALT, "clk_hsi0_alt", "i_clk_hsi0_alt",
	     CLK_CON_GAT_CLK_HSI0_ALT, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_XIU_D1_HSI0_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_xiu_d1_hsi0_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D1_HSI0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_uasc_hsi0_ctrl_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_uasc_hsi0_ctrl_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_CTRL_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_ACLK, "gout_blk_hsi0_uid_uasc_hsi0_link_ipclkport_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_PCLK, "gout_blk_hsi0_uid_uasc_hsi0_link_ipclkport_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_UASC_HSI0_LINK_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_UDBG_I_APB_PCLK, "gout_blk_hsi0_uid_usb31drd_ipclkport_usbdpphy_udbg_i_apb_pclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_UDBG_I_APB_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_I_ACLK, "gout_blk_hsi0_uid_usb31drd_ipclkport_usbdpphy_i_aclk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_USBDPPHY_I_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S1, "clk_blk_hsi0_uid_sysmmu_usb_ipclkport_clk_s1", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S1, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_SLH_AXI_MI_LG_ETR_HSI0_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_slh_axi_mi_lg_etr_hsi0_ipclkport_i_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_LG_ETR_HSI0_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_SLH_AXI_MI_LP1_AOC_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_slh_axi_mi_lp1_aoc_ipclkport_i_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_LP1_AOC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_SLH_AXI_MI_P_HSI0_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_slh_axi_mi_p_hsi0_ipclkport_i_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_SLH_AXI_MI_P_HSI0_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_LH_AXI_SI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_lh_axi_si_lg_etr_hsi0_cu_ipclkport_i_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_LH_AXI_MI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_lh_axi_mi_lg_etr_hsi0_cu_ipclkport_i_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_LG_ETR_HSI0_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_LH_AXI_SI_LP1_AOC_CU_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_lh_axi_si_lp1_aoc_cu_ipclkport_i_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_LP1_AOC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_LH_AXI_MI_LP1_AOC_CU_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_lh_axi_mi_lp1_aoc_cu_ipclkport_i_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_LP1_AOC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_LH_AXI_SI_P_HSI0_CU_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_lh_axi_si_p_hsi0_cu_ipclkport_i_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_SI_P_HSI0_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_LH_AXI_MI_P_HSI0_CU_IPCLKPORT_I_CLK, "clk_blk_hsi0_uid_lh_axi_mi_p_hsi0_cu_ipclkport_i_clk", "mout_clk_hsi0_noc",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_LH_AXI_MI_P_HSI0_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_LH_IPCLKPORT_CLK, "clk_blk_hsi0_uid_rstnsync_clk_hsi0_noc_lh_ipclkport_clk", "dout_clk_hsi0_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_NOC_LH_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_SUSPEND_CLK_26, "clk_blk_hsi0_uid_usb31drd_ipclkport_i_usb31drd_suspend_clk_26", "mout_clk_hsi0_usb20_ref",
	     CLK_CON_GAT_CLK_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_SUSPEND_CLK_26, 21, 0, 0),
};

static const struct samsung_cmu_info hsi0_cmu_info __initconst = {
	.pll_clks		= hsi0_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(hsi0_pll_clks),
	.mux_clks		= hsi0_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(hsi0_mux_clks),
	.div_clks		= hsi0_div_clks,
	.nr_div_clks		= ARRAY_SIZE(hsi0_div_clks),
	.gate_clks		= hsi0_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(hsi0_gate_clks),
	.nr_clk_ids		= CLKS_NR_HSI0,
	.clk_regs		= hsi0_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(hsi0_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_memclk_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_memclk_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.memclk_offset		= GS201_MEMCLK_OFFSET,
	.option_offset		= HSI0_CMU_HSI0_CONTROLLER_OPTION,
};

static void __init gs201_cmu_hsi0_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &hsi0_cmu_info);
}

CLK_OF_DECLARE(gs201_cmu_hsi0, "google,gs201-cmu-hsi0",
	       gs201_cmu_hsi0_init);

/* ---- CMU_HSI2 ---------------------------------------------------------- */

/* Register Offset definitions for CMU_HSI2 (0x14400000) */
#define HSI2_CMU_HSI2_CONTROLLER_OPTION 0x0800
#define PLL_CON0_MUX_CLKCMU_HSI2_NOC_USER                                                                                                  0x0600
#define PLL_CON0_MUX_CLKCMU_HSI2_MMC_CARD_USER                                                                                             0x0610
#define PLL_CON0_MUX_CLKCMU_HSI2_PCIE_USER                                                                                                 0x0620
#define PLL_CON0_MUX_CLKCMU_HSI2_UFS_EMBD_USER                                                                                             0x0630
#define CLK_CON_DIV_DIV_CLK_HSI2_NOCP                                                                                                      0x1800
#define CLK_CON_DIV_DIV_CLK_HSI2_NOC_LH                                                                                                    0x1804
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_GPIO_HSI2UFS_IPCLKPORT_PCLK                                                                           0x2000
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_LH_AXI_SI_P_HSI2_CU_IPCLKPORT_I_CLK                                                                   0x2004
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN                                     0x2008
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN                                     0x200c
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_LH_IPCLKPORT_CLK                                                                0x2010
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_SLH_AXI_MI_P_HSI2_IPCLKPORT_I_CLK                                                                     0x2014
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_ACLK                                                                   0x2018
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_PCLK                                                                   0x201c
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_ACLK                                                                   0x2020
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_PCLK                                                                   0x2024
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S1                                                                          0x2028
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_AS_APB_PCIEPHY_HSI2_IPCLKPORT_PCLKM                                                                  0x202c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK                                                                           0x2030
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPC_HSI2_IPCLKPORT_PCLK                                                                              0x2034
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK                                                                             0x2038
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK                                                                         0x203c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_LH_ACEL_SI_D_HSI2_IPCLKPORT_I_CLK                                                                    0x2040
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_LH_AXI_MI_P_HSI2_CU_IPCLKPORT_I_CLK                                                                  0x2044
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_I_ACLK                                                                            0x2048
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_SDCLKIN                                                                           0x204c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG                                  0x2050
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG                                 0x2054
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG                                  0x2058
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK                                 0x205c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG                                  0x2060
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG                                 0x2064
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG                                  0x2068
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK                                 0x206c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PHY_UDBG_I_APB_PCLK                                             0x2070
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PIPE_PAL_PCIE_INST_0_I_APB_PCLK                                 0x2074
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_SF_PCIEPHY210X2_LN05LPE_QCH_TM_WRAPPER_INST_0_I_APB_PCLK        0x2078
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4A_1_IPCLKPORT_I_CLK                                                                      0x207c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4B_1_IPCLKPORT_I_CLK                                                                      0x2080
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK                                                                             0x2084
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK                                                                             0x2088
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_ACLK                                                                      0x208c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_PCLK                                                                      0x2090
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_ACLK                                                                    0x2094
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_PCLK                                                                    0x2098
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_ACLK                                                                    0x209c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_PCLK                                                                    0x20a0
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_ACLK                                                                      0x20a4
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_PCLK                                                                      0x20a8
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOCP_IPCLKPORT_CLK                                                                 0x20ac
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_IPCLKPORT_CLK                                                                  0x20b0
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK                                                               0x20b4
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_ACLK                                                                             0x20b8
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_PCLK                                                                             0x20bc
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2                                                                         0x20c0
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK                                                                           0x20c4
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_ACLK                                                                 0x20c8
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_PCLK                                                                 0x20cc
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_ACLK                                                                 0x20d0
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_PCLK                                                                 0x20d4
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_ACLK                                                                 0x20d8
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_PCLK                                                                 0x20dc
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_ACLK                                                                 0x20e0
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_PCLK                                                                 0x20e4
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_ACLK                                                                            0x20e8
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO                                                                      0x20ec
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK                                                                         0x20f0
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_D_HSI2_IPCLKPORT_ACLK                                                                            0x20f4
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK                                                                            0x20f8

static const unsigned long hsi2_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_HSI2_NOC_USER,
	PLL_CON0_MUX_CLKCMU_HSI2_MMC_CARD_USER,
	PLL_CON0_MUX_CLKCMU_HSI2_PCIE_USER,
	PLL_CON0_MUX_CLKCMU_HSI2_UFS_EMBD_USER,
	CLK_CON_DIV_DIV_CLK_HSI2_NOCP,
	CLK_CON_DIV_DIV_CLK_HSI2_NOC_LH,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_GPIO_HSI2UFS_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_LH_AXI_SI_P_HSI2_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_SLH_AXI_MI_P_HSI2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S1,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_AS_APB_PCIEPHY_HSI2_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPC_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_LH_ACEL_SI_D_HSI2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_LH_AXI_MI_P_HSI2_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_SDCLKIN,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PHY_UDBG_I_APB_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PIPE_PAL_PCIE_INST_0_I_APB_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_SF_PCIEPHY210X2_LN05LPE_QCH_TM_WRAPPER_INST_0_I_APB_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4A_1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4B_1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOCP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_D_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK,
};

/* List of parent clocks for Muxes in CMU_HSI2 */
PNAME(mout_clkcmu_hsi2_noc_user_p) = { "oscclk", "clkcmu_hsi2_noc" };
PNAME(mout_clkcmu_hsi2_pcie_user_p) = { "oscclk", "clkcmu_hsi2_pcie" };
PNAME(mout_clkcmu_hsi2_ufs_embd_user_p) = { "oscclk", "clkcmu_hsi2_ufs_embd" };
PNAME(mout_clkcmu_hsi2_mmc_card_user_p) = { "oscclk", "clkcmu_hsi2_mmc_card" };

static const struct samsung_mux_clock hsi2_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_HSI2_NOC_USER, "mout_clkcmu_hsi2_noc_user", mout_clkcmu_hsi2_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI2_NOC_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI2_PCIE_USER, "mout_clkcmu_hsi2_pcie_user", mout_clkcmu_hsi2_pcie_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI2_PCIE_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI2_UFS_EMBD_USER, "mout_clkcmu_hsi2_ufs_embd_user", mout_clkcmu_hsi2_ufs_embd_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI2_UFS_EMBD_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_HSI2_MMC_CARD_USER, "mout_clkcmu_hsi2_mmc_card_user", mout_clkcmu_hsi2_mmc_card_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI2_MMC_CARD_USER, 4, 1),
};

static const struct samsung_div_clock hsi2_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_HSI2_NOCP, "dout_clk_hsi2_nocp", "mout_clkcmu_hsi2_noc_user",
	    CLK_CON_DIV_DIV_CLK_HSI2_NOCP, 0, 3),
	DIV(CLK_DOUT_CLK_HSI2_NOC_LH, "dout_clk_hsi2_noc_lh", "mout_clkcmu_hsi2_noc_user",
	    CLK_CON_DIV_DIV_CLK_HSI2_NOC_LH, 0, 3),
};

static const struct samsung_gate_clock hsi2_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_hsi2_cmu_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_sysreg_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_gpio_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_LH_ACEL_SI_D_HSI2_IPCLKPORT_I_CLK, "gout_blk_hsi2_uid_lh_acel_si_d_hsi2_ipclkport_i_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_LH_ACEL_SI_D_HSI2_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_LH_AXI_MI_P_HSI2_CU_IPCLKPORT_I_CLK, "gout_blk_hsi2_uid_lh_axi_mi_p_hsi2_cu_ipclkport_i_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_LH_AXI_MI_P_HSI2_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_XIU_D_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_xiu_d_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_D_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_xiu_p_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_ppmu_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_ppmu_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_003_g4x2_dwc_pcie_ctl_inst_0_slv_aclk_ug", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_003_g4x2_dwc_pcie_ctl_inst_0_dbi_aclk_ug", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PIPE_PAL_PCIE_INST_0_I_APB_PCLK, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcs_pma_inst_0_pipe_pal_pcie_inst_0_i_apb_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PIPE_PAL_PCIE_INST_0_I_APB_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_003_pcie_sub_ctrl_inst_0_i_driver_apb_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_IPCLKPORT_CLK, "gout_blk_hsi2_uid_rstnsync_clk_hsi2_noc_ipclkport_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK, "gout_blk_hsi2_uid_rstnsync_clk_hsi2_oscclk_ipclkport_clk", "oscclk",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2, "gout_blk_hsi2_uid_sysmmu_hsi2_ipclkport_clk_s2", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_ssmt_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_003_g4x2_dwc_pcie_ctl_inst_0_mstr_aclk_ug", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_G4X2_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4A_1_IPCLKPORT_I_CLK, "gout_blk_hsi2_uid_pcie_ia_gen4a_1_ipclkport_i_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4A_1_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_d_tzpc_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_ACLK, "gout_blk_hsi2_uid_ufs_embd_ipclkport_i_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK, "gout_blk_hsi2_uid_ufs_embd_ipclkport_i_fmp_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO, "gout_blk_hsi2_uid_ufs_embd_ipclkport_i_clk_unipro", "mout_clkcmu_hsi2_ufs_embd_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4B_1_IPCLKPORT_I_CLK, "gout_blk_hsi2_uid_pcie_ia_gen4b_1_ipclkport_i_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4B_1_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN, "clk_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_003_pcie_sub_ctrl_inst_0_phy_refclk_in", "mout_clkcmu_hsi2_pcie_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_003_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN, "clk_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_004_pcie_sub_ctrl_inst_0_phy_refclk_in", "mout_clkcmu_hsi2_pcie_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_PHY_REFCLK_IN, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_004_g4x1_dwc_pcie_ctl_inst_0_dbi_aclk_ug", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_DBI_ACLK_UG, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_004_g4x1_dwc_pcie_ctl_inst_0_slv_aclk_ug", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_SLV_ACLK_UG, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_004_g4x1_dwc_pcie_ctl_inst_0_mstr_aclk_ug", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_G4X1_DWC_PCIE_CTL_INST_0_MSTR_ACLK_UG, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcie_004_pcie_sub_ctrl_inst_0_i_driver_apb_clk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCIE_004_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_GPC_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_gpc_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPC_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_ssmt_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_SSMT_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_I_ACLK, "gout_blk_hsi2_uid_mmc_card_ipclkport_i_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_I_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_SDCLKIN, "gout_blk_hsi2_uid_mmc_card_ipclkport_sdclkin", "mout_clkcmu_hsi2_mmc_card_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_MMC_CARD_IPCLKPORT_SDCLKIN, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_qe_pcie_gen4a_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_qe_pcie_gen4a_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4A_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_qe_pcie_gen4b_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_qe_pcie_gen4b_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_PCIE_GEN4B_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_qe_ufs_embd_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_qe_ufs_embd_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_UFS_EMBD_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_uasc_pcie_gen4a_dbi_1_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_uasc_pcie_gen4a_dbi_1_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_DBI_1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_uasc_pcie_gen4a_slv_1_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_uasc_pcie_gen4a_slv_1_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4A_SLV_1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_uasc_pcie_gen4b_dbi_1_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_uasc_pcie_gen4b_dbi_1_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_DBI_1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_uasc_pcie_gen4b_slv_1_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_uasc_pcie_gen4b_slv_1_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_UASC_PCIE_GEN4B_SLV_1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PHY_UDBG_I_APB_PCLK, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcs_pma_inst_0_phy_udbg_i_apb_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_PHY_UDBG_I_APB_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_ACLK, "gout_blk_hsi2_uid_qe_mmc_card_hsi2_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_PCLK, "gout_blk_hsi2_uid_qe_mmc_card_hsi2_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_QE_MMC_CARD_HSI2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_ACLK, "clk_blk_hsi2_uid_ssmt_pcie_ia_gen4a_1_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_PCLK, "clk_blk_hsi2_uid_ssmt_pcie_ia_gen4a_1_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4A_1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_ACLK, "clk_blk_hsi2_uid_ssmt_pcie_ia_gen4b_1_ipclkport_aclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_PCLK, "clk_blk_hsi2_uid_ssmt_pcie_ia_gen4b_1_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_SSMT_PCIE_IA_GEN4B_1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_AS_APB_PCIEPHY_HSI2_IPCLKPORT_PCLKM, "gout_blk_hsi2_uid_as_apb_pciephy_hsi2_ipclkport_pclkm", "dout_clk_hsi2_nocp",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_AS_APB_PCIEPHY_HSI2_IPCLKPORT_PCLKM, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_SF_PCIEPHY210X2_LN05LPE_QCH_TM_WRAPPER_INST_0_I_APB_PCLK, "gout_blk_hsi2_uid_pcie_gen4_1_ipclkport_pcs_pma_inst_0_sf_pciephy210x2_ln05lpe_qch_tm_wrapper_inst_0_i_apb_pclk", "dout_clk_hsi2_nocp",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_GEN4_1_IPCLKPORT_PCS_PMA_INST_0_SF_PCIEPHY210X2_LN05LPE_QCH_TM_WRAPPER_INST_0_I_APB_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOCP_IPCLKPORT_CLK, "gout_blk_hsi2_uid_rstnsync_clk_hsi2_nocp_ipclkport_clk", "dout_clk_hsi2_nocp",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOCP_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_GPIO_HSI2UFS_IPCLKPORT_PCLK, "clk_blk_hsi2_uid_gpio_hsi2ufs_ipclkport_pclk", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_GPIO_HSI2UFS_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S1, "clk_blk_hsi2_uid_sysmmu_hsi2_ipclkport_clk_s1", "mout_clkcmu_hsi2_noc_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S1, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_SLH_AXI_MI_P_HSI2_IPCLKPORT_I_CLK, "clk_blk_hsi2_uid_slh_axi_mi_p_hsi2_ipclkport_i_clk", "dout_clk_hsi2_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_SLH_AXI_MI_P_HSI2_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_LH_AXI_SI_P_HSI2_CU_IPCLKPORT_I_CLK, "clk_blk_hsi2_uid_lh_axi_si_p_hsi2_cu_ipclkport_i_clk", "dout_clk_hsi2_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_LH_AXI_SI_P_HSI2_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_LH_IPCLKPORT_CLK, "clk_blk_hsi2_uid_rstnsync_clk_hsi2_noc_lh_ipclkport_clk", "dout_clk_hsi2_noc_lh",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_NOC_LH_IPCLKPORT_CLK, 21, 0, 0),
};

static const struct samsung_cmu_info hsi2_cmu_info __initconst = {
	.mux_clks		= hsi2_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(hsi2_mux_clks),
	.div_clks		= hsi2_div_clks,
	.nr_div_clks		= ARRAY_SIZE(hsi2_div_clks),
	.gate_clks		= hsi2_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(hsi2_gate_clks),
	.nr_clk_ids		= CLKS_NR_HSI2,
	.clk_regs		= hsi2_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(hsi2_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_memclk_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_memclk_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.memclk_offset		= GS201_MEMCLK_OFFSET,
	.option_offset		= HSI2_CMU_HSI2_CONTROLLER_OPTION,
};

static void __init gs201_cmu_hsi2_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &hsi2_cmu_info);
}

CLK_OF_DECLARE(gs201_cmu_hsi2, "google,gs201-cmu-hsi2",
	       gs201_cmu_hsi2_init);

/* ---- CMU_APM ----------------------------------------------------------- */

/* Register Offset definitions for CMU_APM (0x18000000) */
#define CLK_CON_MUX_MUX_CLKCMU_APM_FUNC                                                    0x1000
#define CLK_CON_MUX_MUX_CLKCMU_APM_FUNCSRC                                                 0x1004
#define CLK_CON_DIV_DIV_CLK_APM_BOOST                                                      0x1800
#define CLK_CON_DIV_DIV_CLK_APM_I3C_PMIC                                                   0x1804
#define CLK_CON_DIV_DIV_CLK_APM_NOC_LH                                                     0x1808
#define CLK_CON_DIV_DIV_CLK_APM_USI0_UART                                                  0x180c
#define CLK_CON_DIV_DIV_CLK_APM_USI0_USI                                                   0x1810
#define CLK_CON_DIV_DIV_CLK_APM_USI1_UART                                                  0x1814
#define CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2APM_IPCLKPORT_PCLK                 0x2000
#define CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2AP_IPCLKPORT_PCLK                  0x2004
#define CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2PMU_IPCLKPORT_PCLK                 0x2008
#define CLK_CON_GAT_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK                             0x200c
#define CLK_CON_GAT_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_PCLK                          0x2010
#define CLK_CON_GAT_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_SCLK                          0x2014
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LG_DBGCORE_CD_IPCLKPORT_I_CLK                0x2018
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK              0x201c
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LP0_AOC_CU_IPCLKPORT_I_CLK                   0x2020
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_P_ALIVE_CU_IPCLKPORT_I_CLK                   0x2024
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LG_DBGCORE_CD_IPCLKPORT_I_CLK                0x2028
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK              0x202c
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LP0_AOC_CU_IPCLKPORT_I_CLK                   0x2030
#define CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_P_ALIVE_CU_IPCLKPORT_I_CLK                   0x2034
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_APM_AUR_IPCLKPORT_PCLK                         0x2038
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCA32_IPCLKPORT_PCLK                       0x203c
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCF1_IPCLKPORT_PCLK                        0x2040
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCP6_IPCLKPORT_PCLK                        0x2044
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR0_IPCLKPORT_PCLK                         0x2048
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR1_IPCLKPORT_PCLK                         0x204c
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR2_IPCLKPORT_PCLK                         0x2050
#define CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR3_IPCLKPORT_PCLK                         0x2054
#define CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_DBGCORE_IPCLKPORT_CLK           0x2058
#define CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_IPCLKPORT_CLK                   0x205c
#define CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK                0x2060
#define CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_LH_IPCLKPORT_CLK                  0x2064
#define CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_MI_LP0_AOC_IPCLKPORT_I_CLK                     0x2068
#define CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_MI_P_ALIVE_IPCLKPORT_I_CLK                     0x206c
#define CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_SI_LG_DBGCORE_IPCLKPORT_I_CLK                  0x2070
#define CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_SI_LG_SCAN2DRAM_IPCLKPORT_I_CLK                0x2074
#define CLK_CON_GAT_CLK_CMU_BOOST_OPTION1                                                  0x2078
#define CLK_CON_GAT_CLK_NOCL0_BOOST_OPTION1                                                0x207c
#define CLK_CON_GAT_CLK_NOCL1B_BOOST_OPTION1                                               0x2080
#define CLK_CON_GAT_GATE_CLKCMU_APM_FUNC                                                   0x2084
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK                       0x2088
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_FAR_ALIVE_IPCLKPORT_PCLK                   0x208c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK                        0x2090
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK                              0x2094
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_TRTC_IPCLKPORT_PCLK                             0x2098
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_IPCLK                         0x209c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_PCLK                          0x20a0
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_IPCLK                          0x20a4
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_PCLK                           0x20a8
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_IPCLK                         0x20ac
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_PCLK                          0x20b0
#define CLK_CON_GAT_GOUT_BLK_APM_UID_D_TZPC_APM_IPCLKPORT_PCLK                             0x20b4
#define CLK_CON_GAT_GOUT_BLK_APM_UID_GPC_APM_IPCLKPORT_PCLK                                0x20b8
#define CLK_CON_GAT_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK                       0x20bc
#define CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK                                 0x20c0
#define CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK                                 0x20c4
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LH_AXI_MI_IG_SWD_IPCLKPORT_I_CLK                      0x20c8
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LH_AXI_SI_D_APM_IPCLKPORT_I_CLK                       0x20cc
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AOC_IPCLKPORT_PCLK                        0x20d0
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK                         0x20d4
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_GSA_IPCLKPORT_PCLK                        0x20d8
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_SWD_IPCLKPORT_PCLK                        0x20dc
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_TPU_IPCLKPORT_PCLK                        0x20e0
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK                     0x20e4
#define CLK_CON_GAT_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK                           0x20e8
#define CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK                         0x20ec
#define CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK                         0x20f0
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_IPCLKPORT_CLK                    0x20f4
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_UART_IPCLKPORT_CLK              0x20f8
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_USI_IPCLKPORT_CLK               0x20fc
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI1_UART_IPCLKPORT_CLK              0x2100
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_ACLK                             0x2104
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_PCLK                             0x2108
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_ACLK                        0x210c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_PCLK                        0x2110
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK        0x2114
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SYSMMU_D_APM_IPCLKPORT_CLK_S2                         0x2118
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK                             0x211c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_ACLK                               0x2120
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_PCLK                               0x2124
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_ACLK                           0x2128
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_PCLK                           0x212c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_ACLK                            0x2130
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_PCLK                            0x2134
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_ACLK                           0x2138
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_PCLK                           0x213c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_ACLK                           0x2140
#define CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_PCLK                           0x2144
#define CLK_CON_GAT_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK                                0x2148
#define CLK_CON_GAT_GOUT_BLK_APM_UID_XIU_DP_ALIVE_IPCLKPORT_ACLK                           0x214c

static const unsigned long apm_clk_regs[] __initconst = {
	CLK_CON_MUX_MUX_CLKCMU_APM_FUNC,
	CLK_CON_MUX_MUX_CLKCMU_APM_FUNCSRC,
	CLK_CON_DIV_DIV_CLK_APM_BOOST,
	CLK_CON_DIV_DIV_CLK_APM_I3C_PMIC,
	CLK_CON_DIV_DIV_CLK_APM_NOC_LH,
	CLK_CON_DIV_DIV_CLK_APM_USI0_UART,
	CLK_CON_DIV_DIV_CLK_APM_USI0_USI,
	CLK_CON_DIV_DIV_CLK_APM_USI1_UART,
	CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2AP_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2PMU_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LG_DBGCORE_CD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LP0_AOC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_P_ALIVE_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LG_DBGCORE_CD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LP0_AOC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_P_ALIVE_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_APM_AUR_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCA32_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCF1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCP6_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR2_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR3_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_DBGCORE_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_MI_LP0_AOC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_MI_P_ALIVE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_SI_LG_DBGCORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_SI_LG_SCAN2DRAM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_CMU_BOOST_OPTION1,
	CLK_CON_GAT_CLK_NOCL0_BOOST_OPTION1,
	CLK_CON_GAT_CLK_NOCL1B_BOOST_OPTION1,
	CLK_CON_GAT_GATE_CLKCMU_APM_FUNC,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_FAR_ALIVE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_TRTC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_IPCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_IPCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_IPCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_D_TZPC_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_GPC_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LH_AXI_MI_IG_SWD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LH_AXI_SI_D_APM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AOC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_GSA_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_SWD_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_TPU_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_UART_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI1_UART_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SYSMMU_D_APM_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_XIU_DP_ALIVE_IPCLKPORT_ACLK,
};

/* List of parent clocks for Muxes in CMU_APM */
PNAME(mout_clkcmu_apm_func_p) = { "oscclk", "mout_clkcmu_apm_funcsrc", "pad_clk_apm", "oscclk" };
PNAME(mout_clkcmu_apm_funcsrc_p) = { "fout_alv_div2_apm_pll", "fout_alv_div4_apm_pll", "fout_alv_div16_apm_pll", "fout_alv_div8_apm_pll" };

static const struct samsung_mux_clock apm_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_APM_FUNC, "mout_clkcmu_apm_func", mout_clkcmu_apm_func_p,
	    CLK_CON_MUX_MUX_CLKCMU_APM_FUNC, 0, 2),
	MUX(CLK_MOUT_CLKCMU_APM_FUNCSRC, "mout_clkcmu_apm_funcsrc", mout_clkcmu_apm_funcsrc_p,
	    CLK_CON_MUX_MUX_CLKCMU_APM_FUNCSRC, 0, 2),
};

static const struct samsung_div_clock apm_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_APM_BOOST, "dout_clk_apm_boost", "gout_clkcmu_apm_func",
	    CLK_CON_DIV_DIV_CLK_APM_BOOST, 0, 2),
	DIV(CLK_DOUT_CLK_APM_USI0_USI, "dout_clk_apm_usi0_usi", "gout_clkcmu_apm_func",
	    CLK_CON_DIV_DIV_CLK_APM_USI0_USI, 0, 7),
	DIV(CLK_DOUT_CLK_APM_USI0_UART, "dout_clk_apm_usi0_uart", "gout_clkcmu_apm_func",
	    CLK_CON_DIV_DIV_CLK_APM_USI0_UART, 0, 7),
	DIV(CLK_DOUT_CLK_APM_USI1_UART, "dout_clk_apm_usi1_uart", "gout_clkcmu_apm_func",
	    CLK_CON_DIV_DIV_CLK_APM_USI1_UART, 0, 7),
	DIV(CLK_DOUT_CLK_APM_I3C_PMIC, "dout_clk_apm_i3c_pmic", "gout_clkcmu_apm_func",
	    CLK_CON_DIV_DIV_CLK_APM_I3C_PMIC, 0, 4),
	DIV(CLK_DOUT_CLK_APM_NOC_LH, "dout_clk_apm_noc_lh", "gout_clkcmu_apm_func",
	    CLK_CON_DIV_DIV_CLK_APM_NOC_LH, 0, 3),
};

static const struct samsung_gate_clock apm_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_APM_UID_LH_AXI_SI_D_APM_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lh_axi_si_d_apm_ipclkport_i_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LH_AXI_SI_D_APM_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_IPCLKPORT_CLK, "gout_blk_apm_uid_rstnsync_clk_apm_noc_ipclkport_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_wdt_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_sysreg_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm_ap_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_pmu_alive_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK, "gout_blk_apm_uid_intmem_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK, "gout_blk_apm_uid_intmem_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK, "gout_blk_apm_uid_pmu_intr_gen_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_XIU_DP_ALIVE_IPCLKPORT_ACLK, "gout_blk_apm_uid_xiu_dp_alive_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_XIU_DP_ALIVE_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK, "clk_blk_apm_uid_apm_cmu_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK, "gout_blk_apm_uid_grebeintegration_ipclkport_hclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_gpio_alive_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_TRTC_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_trtc_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_TRTC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_D_TZPC_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_d_tzpc_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_D_TZPC_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM_AOC_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm_aoc_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AOC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_ap_dbgcore_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_rtc_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM_GSA_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm_gsa_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_GSA_IPCLKPORT_PCLK, 21, 0, 0),
	/* root of every APM bus clock (PMU, ALIVE GPIO, mailboxes): never gate */
	GATE(CLK_GOUT_CLKCMU_APM_FUNC, "gout_clkcmu_apm_func", "mout_clkcmu_apm_func",
	     CLK_CON_GAT_GATE_CLKCMU_APM_FUNC, 21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_ACLK, "gout_blk_apm_uid_ssmt_d_apm_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_ssmt_d_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_D_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_ACLK, "gout_blk_apm_uid_ssmt_lg_dbgcore_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_PCLK, "gout_blk_apm_uid_ssmt_lg_dbgcore_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SSMT_LG_DBGCORE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SYSMMU_D_APM_IPCLKPORT_CLK_S2, "gout_blk_apm_uid_sysmmu_d_apm_ipclkport_clk_s2", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SYSMMU_D_APM_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_GPC_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_gpc_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_GPC_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_ACLK, "gout_blk_apm_uid_uasc_apm_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_uasc_apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_ACLK, "gout_blk_apm_uid_uasc_dbgcore_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_PCLK, "gout_blk_apm_uid_uasc_dbgcore_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_DBGCORE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_ACLK, "gout_blk_apm_uid_uasc_p_alive_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_PCLK, "gout_blk_apm_uid_uasc_p_alive_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_P_ALIVE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_ACLK, "gout_blk_apm_uid_uasc_lp0_aoc_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_PCLK, "gout_blk_apm_uid_uasc_lp0_aoc_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_LP0_AOC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_GPIO_FAR_ALIVE_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_gpio_far_alive_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_FAR_ALIVE_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK, "gout_blk_apm_uid_rom_crc32_host_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK, "gout_blk_apm_uid_rom_crc32_host_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK, "gout_blk_apm_uid_ss_dbgcore_ipclkport_ss_dbgcore_ipclkport_hclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM_SWD_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm_swd_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_SWD_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM_TPU_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm_tpu_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_TPU_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_NOCL1B_BOOST_OPTION1, "clk_nocl1b_boost_option1", "dout_clk_apm_boost",
	     CLK_CON_GAT_CLK_NOCL1B_BOOST_OPTION1, 21, 0, 0),
	GATE(CLK_CLK_NOCL0_BOOST_OPTION1, "clk_nocl0_boost_option1", "dout_clk_apm_boost",
	     CLK_CON_GAT_CLK_NOCL0_BOOST_OPTION1, 21, 0, 0),
	GATE(CLK_CLK_CMU_BOOST_OPTION1, "clk_cmu_boost_option1", "dout_clk_apm_boost",
	     CLK_CON_GAT_CLK_CMU_BOOST_OPTION1, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LH_AXI_MI_IG_SWD_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lh_axi_mi_ig_swd_ipclkport_i_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LH_AXI_MI_IG_SWD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_ACLK, "gout_blk_apm_uid_uasc_ig_swd_ipclkport_aclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_PCLK, "gout_blk_apm_uid_uasc_ig_swd_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_UASC_IG_SWD_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_PCLK, "gout_blk_apm_uid_apm_usi0_uart_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_PCLK, "gout_blk_apm_uid_apm_usi1_uart_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_PCLK, "gout_blk_apm_uid_apm_usi0_usi_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_UART_IPCLKPORT_CLK, "gout_blk_apm_uid_rstnsync_clk_apm_usi0_uart_ipclkport_clk", "dout_clk_apm_usi0_uart",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_UART_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI1_UART_IPCLKPORT_CLK, "gout_blk_apm_uid_rstnsync_clk_apm_usi1_uart_ipclkport_clk", "dout_clk_apm_usi1_uart",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI1_UART_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_USI_IPCLKPORT_CLK, "gout_blk_apm_uid_rstnsync_clk_apm_usi0_usi_ipclkport_clk", "dout_clk_apm_usi0_usi",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_USI0_USI_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_IPCLK, "gout_blk_apm_uid_apm_usi0_uart_ipclkport_ipclk", "dout_clk_apm_usi0_uart",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_UART_IPCLKPORT_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_IPCLK, "gout_blk_apm_uid_apm_usi0_usi_ipclkport_ipclk", "dout_clk_apm_usi0_usi",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI0_USI_IPCLKPORT_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_IPCLK, "gout_blk_apm_uid_apm_usi1_uart_ipclkport_ipclk", "dout_clk_apm_usi1_uart",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APM_USI1_UART_IPCLKPORT_IPCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AOCA32_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aoca32_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCA32_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AOCF1_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aocf1_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCF1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AOCP6_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aocp6_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AOCP6_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AUR0_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aur0_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AUR1_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aur1_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AUR2_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aur2_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_AP_AUR3_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_ap_aur3_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_AP_AUR3_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_PCLK, "clk_blk_apm_uid_apm_i3c_pmic_ipclkport_i_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_SCLK, "clk_blk_apm_uid_apm_i3c_pmic_ipclkport_i_sclk", "dout_clk_apm_i3c_pmic",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APM_I3C_PMIC_IPCLKPORT_I_SCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2PMU_IPCLKPORT_PCLK, "clk_blk_apm_uid_apbif_intcomb_vgpio2pmu_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2PMU_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2AP_IPCLKPORT_PCLK, "clk_blk_apm_uid_apbif_intcomb_vgpio2ap_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2AP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2APM_IPCLKPORT_PCLK, "clk_blk_apm_uid_apbif_intcomb_vgpio2apm_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APBIF_INTCOMB_VGPIO2APM_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK, "clk_blk_apm_uid_rstnsync_clk_apm_i3c_pmic_ipclkport_clk", "dout_clk_apm_i3c_pmic",
	     CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_MAILBOX_APM_AUR_IPCLKPORT_PCLK, "clk_blk_apm_uid_mailbox_apm_aur_ipclkport_pclk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_MAILBOX_APM_AUR_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_SLH_AXI_SI_LG_DBGCORE_IPCLKPORT_I_CLK, "clk_blk_apm_uid_slh_axi_si_lg_dbgcore_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_SI_LG_DBGCORE_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_SLH_AXI_SI_LG_SCAN2DRAM_IPCLKPORT_I_CLK, "clk_blk_apm_uid_slh_axi_si_lg_scan2dram_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_SI_LG_SCAN2DRAM_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_SLH_AXI_MI_P_ALIVE_IPCLKPORT_I_CLK, "clk_blk_apm_uid_slh_axi_mi_p_alive_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_MI_P_ALIVE_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_SLH_AXI_MI_LP0_AOC_IPCLKPORT_I_CLK, "clk_blk_apm_uid_slh_axi_mi_lp0_aoc_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_SLH_AXI_MI_LP0_AOC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_SI_LG_DBGCORE_CD_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_si_lg_dbgcore_cd_ipclkport_i_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LG_DBGCORE_CD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_MI_LG_DBGCORE_CD_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_mi_lg_dbgcore_cd_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LG_DBGCORE_CD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_SI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_si_lg_scan2dram_cd_ipclkport_i_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_MI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_mi_lg_scan2dram_cd_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LG_SCAN2DRAM_CD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_SI_LP0_AOC_CU_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_si_lp0_aoc_cu_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_LP0_AOC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_MI_LP0_AOC_CU_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_mi_lp0_aoc_cu_ipclkport_i_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_LP0_AOC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_SI_P_ALIVE_CU_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_si_p_alive_cu_ipclkport_i_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_SI_P_ALIVE_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_LH_AXI_MI_P_ALIVE_CU_IPCLKPORT_I_CLK, "clk_blk_apm_uid_lh_axi_mi_p_alive_cu_ipclkport_i_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_LH_AXI_MI_P_ALIVE_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_LH_IPCLKPORT_CLK, "clk_blk_apm_uid_rstnsync_clk_apm_noc_lh_ipclkport_clk", "dout_clk_apm_noc_lh",
	     CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_NOC_LH_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_IPCLKPORT_CLK, "clk_blk_apm_uid_rstnsync_clk_apm_grebe_ipclkport_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_DBGCORE_IPCLKPORT_CLK, "clk_blk_apm_uid_rstnsync_clk_apm_grebe_dbgcore_ipclkport_clk", "gout_clkcmu_apm_func",
	     CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_GREBE_DBGCORE_IPCLKPORT_CLK, 21, 0, 0),
};

static const struct samsung_cmu_info apm_cmu_info __initconst = {
	.mux_clks		= apm_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(apm_mux_clks),
	.div_clks		= apm_div_clks,
	.nr_div_clks		= ARRAY_SIZE(apm_div_clks),
	.gate_clks		= apm_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(apm_gate_clks),
	.nr_clk_ids		= CLKS_NR_APM,
	.clk_regs		= apm_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(apm_clk_regs),
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_memclk_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_memclk_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.memclk_offset		= GS201_MEMCLK_OFFSET,
	/*
	 * As on gs101 the option register is left alone: ABL already enables the
	 * global automatic clock gating. The fout_alv_div*_apm_pll inputs come
	 * from the ALIVE PLL (not modelled), fixed clocks in DT.
	 */
};

static void __init gs201_cmu_apm_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &apm_cmu_info);
}

CLK_OF_DECLARE(gs201_cmu_apm, "google,gs201-cmu-apm",
	       gs201_cmu_apm_init);

/* ---- CMU_MISC ---------------------------------------------------------- */

/* Register Offset definitions for CMU_MISC (0x10010000) */
#define MISC_CMU_MISC_CONTROLLER_OPTION 0x0800
#define PLL_CON0_MUX_CLKCMU_MISC_NOC_USER                                                    0x0600
#define PLL_CON0_MUX_CLKCMU_MISC_SSS_USER                                                    0x0610
#define CLK_CON_DIV_DIV_CLK_MISC_GIC                                                         0x1800
#define CLK_CON_DIV_DIV_CLK_MISC_GIC_LH                                                      0x1804
#define CLK_CON_DIV_DIV_CLK_MISC_NOCP                                                        0x1808
#define CLK_CON_DIV_DIV_CLK_MISC_NOCP_LH                                                     0x180c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_IPCLKPORT_I_CLK            0x2000
#define CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_MI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK         0x2004
#define CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_SI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK         0x2008
#define CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_IPCLKPORT_I_CLK            0x200c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AXI_SI_P_GIC_CU_IPCLKPORT_I_CLK                      0x2010
#define CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AXI_SI_P_MISC_CU_IPCLKPORT_I_CLK                     0x2014
#define CLK_CON_GAT_CLK_BLK_MISC_UID_MISC_CMU_MISC_IPCLKPORT_PCLK                            0x2018
#define CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK                         0x201c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_I_OSCCLK                         0x2020
#define CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK                          0x2024
#define CLK_CON_GAT_CLK_BLK_MISC_UID_PDMA1_IPCLKPORT_ACLK                                    0x2028
#define CLK_CON_GAT_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_ACLK                                 0x202c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_PCLK                                 0x2030
#define CLK_CON_GAT_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_ACLK                                0x2034
#define CLK_CON_GAT_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_PCLK                                0x2038
#define CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_LH_IPCLKPORT_CLK                  0x203c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_LH_IPCLKPORT_CLK                 0x2040
#define CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_OSCCLK_IPCLKPORT_CLK                  0x2044
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SLH_AXI_MI_P_GIC_IPCLKPORT_I_CLK                        0x2048
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SLH_AXI_MI_P_MISC_IPCLKPORT_I_CLK                       0x204c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SPDMA1_IPCLKPORT_ACLK                                   0x2050
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_ACLK                               0x2054
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_PCLK                               0x2058
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_ACLK                              0x205c
#define CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_PCLK                              0x2060
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_ADM_AHB_G_SSS_IPCLKPORT_HCLKM                          0x2064
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_AD_APB_DIT_IPCLKPORT_PCLKM                             0x2068
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_AD_APB_PUF_IPCLKPORT_PCLKM                             0x206c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_DIT_IPCLKPORT_ICLKL2A                                  0x2070
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_D_TZPC_MISC_IPCLKPORT_PCLK                             0x2074
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_GIC_IPCLKPORT_GICCLK                                   0x2078
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_GPC_MISC_IPCLKPORT_PCLK                                0x207c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_ACEL_SI_D_MISC_IPCLKPORT_I_CLK                      0x2080
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK        0x2084
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK        0x2088
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_ID_SSS_IPCLKPORT_I_CLK                       0x208c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_P_GIC_CU_IPCLKPORT_I_CLK                     0x2090
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_P_MISC_CU_IPCLKPORT_I_CLK                    0x2094
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_SI_ID_SSS_IPCLKPORT_I_CLK                       0x2098
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_MCT_IPCLKPORT_PCLK                                     0x209c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_PCLK                            0x20a0
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_PCLK                            0x20a4
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_PCLK                             0x20a8
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_PDMA0_IPCLKPORT_ACLK                                   0x20ac
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_ACLK                               0x20b0
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_PCLK                               0x20b4
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_PUF_IPCLKPORT_I_CLK                                    0x20b8
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_ACLK                                  0x20bc
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_PCLK                                  0x20c0
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_ACLK                                0x20c4
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_PCLK                                0x20c8
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_ACLK                                 0x20cc
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_PCLK                                 0x20d0
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_ACLK                               0x20d4
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_PCLK                               0x20d8
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_ACLK                                  0x20dc
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_PCLK                                  0x20e0
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_IPCLKPORT_CLK                    0x20e4
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCD_IPCLKPORT_CLK                   0x20e8
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_IPCLKPORT_CLK                   0x20ec
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_SSS_IPCLKPORT_CLK                    0x20f0
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_ACLK                                  0x20f4
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_PCLK                                  0x20f8
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SPDMA0_IPCLKPORT_ACLK                                  0x20fc
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_ACLK                                0x2100
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_PCLK                                0x2104
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_ACLK                              0x2108
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_PCLK                              0x210c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_ACLK                               0x2110
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_PCLK                               0x2114
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_ACLK                             0x2118
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_PCLK                             0x211c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_ACLK                                0x2120
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_PCLK                                0x2124
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_ACLK                                   0x2128
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_PCLK                                   0x212c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSMMU_MISC_IPCLKPORT_CLK_S2                           0x2130
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSMMU_SSS_IPCLKPORT_CLK_S1                            0x2134
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSREG_MISC_IPCLKPORT_PCLK                             0x2138
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_TMU_SUB_IPCLKPORT_PCLK                                 0x213c
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_TMU_TOP_IPCLKPORT_PCLK                                 0x2140
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_WDT_CLUSTER0_IPCLKPORT_PCLK                            0x2144
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_WDT_CLUSTER1_IPCLKPORT_PCLK                            0x2148
#define CLK_CON_GAT_GOUT_BLK_MISC_UID_XIU_D_MISC_IPCLKPORT_ACLK                              0x214c

static const unsigned long misc_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_MISC_NOC_USER,
	PLL_CON0_MUX_CLKCMU_MISC_SSS_USER,
	CLK_CON_DIV_DIV_CLK_MISC_GIC,
	CLK_CON_DIV_DIV_CLK_MISC_GIC_LH,
	CLK_CON_DIV_DIV_CLK_MISC_NOCP,
	CLK_CON_DIV_DIV_CLK_MISC_NOCP_LH,
	CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_MI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_SI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AXI_SI_P_GIC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AXI_SI_P_MISC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_MISC_CMU_MISC_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_I_OSCCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_PDMA1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_LH_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SLH_AXI_MI_P_GIC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SLH_AXI_MI_P_MISC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SPDMA1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_ADM_AHB_G_SSS_IPCLKPORT_HCLKM,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_AD_APB_DIT_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_AD_APB_PUF_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_DIT_IPCLKPORT_ICLKL2A,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_D_TZPC_MISC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_GIC_IPCLKPORT_GICCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_GPC_MISC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_ACEL_SI_D_MISC_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_ID_SSS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_P_GIC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_P_MISC_CU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_SI_ID_SSS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_MCT_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_PDMA0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_PUF_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCD_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_SSS_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SPDMA0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSMMU_MISC_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSMMU_SSS_IPCLKPORT_CLK_S1,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSREG_MISC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_TMU_SUB_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_TMU_TOP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_WDT_CLUSTER0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_WDT_CLUSTER1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MISC_UID_XIU_D_MISC_IPCLKPORT_ACLK,
};

/* List of parent clocks for Muxes in CMU_MISC */
PNAME(mout_clkcmu_misc_noc_user_p) = { "oscclk", "clkcmu_misc_noc" };
PNAME(mout_clkcmu_misc_sss_user_p) = { "oscclk", "clkcmu_misc_sss" };

static const struct samsung_mux_clock misc_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_MISC_NOC_USER, "mout_clkcmu_misc_noc_user", mout_clkcmu_misc_noc_user_p,
	    PLL_CON0_MUX_CLKCMU_MISC_NOC_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_MISC_SSS_USER, "mout_clkcmu_misc_sss_user", mout_clkcmu_misc_sss_user_p,
	    PLL_CON0_MUX_CLKCMU_MISC_SSS_USER, 4, 1),
};

static const struct samsung_div_clock misc_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_MISC_NOCP, "dout_clk_misc_nocp", "mout_clkcmu_misc_noc_user",
	    CLK_CON_DIV_DIV_CLK_MISC_NOCP, 0, 3),
	DIV(CLK_DOUT_CLK_MISC_GIC, "dout_clk_misc_gic", "mout_clkcmu_misc_noc_user",
	    CLK_CON_DIV_DIV_CLK_MISC_GIC, 0, 3),
	DIV(CLK_DOUT_CLK_MISC_GIC_LH, "dout_clk_misc_gic_lh", "dout_clk_misc_gic",
	    CLK_CON_DIV_DIV_CLK_MISC_GIC_LH, 0, 3),
	DIV(CLK_DOUT_CLK_MISC_NOCP_LH, "dout_clk_misc_nocp_lh", "dout_clk_misc_nocp",
	    CLK_CON_DIV_DIV_CLK_MISC_NOCP_LH, 0, 3),
};

static const struct samsung_gate_clock misc_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_MISC_UID_SYSREG_MISC_IPCLKPORT_PCLK, "gout_blk_misc_uid_sysreg_misc_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSREG_MISC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_WDT_CLUSTER1_IPCLKPORT_PCLK, "gout_blk_misc_uid_wdt_cluster1_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_WDT_CLUSTER1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_WDT_CLUSTER0_IPCLKPORT_PCLK, "gout_blk_misc_uid_wdt_cluster0_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_WDT_CLUSTER0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_IPCLKPORT_CLK, "gout_blk_misc_uid_rstnsync_clk_misc_nocp_ipclkport_clk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_OSCCLK_IPCLKPORT_CLK, "clk_blk_misc_uid_rstnsync_clk_misc_oscclk_ipclkport_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_OSCCLK_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_IPCLKPORT_CLK, "gout_blk_misc_uid_rstnsync_clk_misc_gic_ipclkport_clk", "dout_clk_misc_gic",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_PCLK, "gout_blk_misc_uid_otp_con_bira_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_GIC_IPCLKPORT_GICCLK, "gout_blk_misc_uid_gic_ipclkport_gicclk", "dout_clk_misc_gic",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_GIC_IPCLKPORT_GICCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_MCT_IPCLKPORT_PCLK, "gout_blk_misc_uid_mct_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_MCT_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_PCLK, "gout_blk_misc_uid_otp_con_top_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_D_TZPC_MISC_IPCLKPORT_PCLK, "gout_blk_misc_uid_d_tzpc_misc_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_D_TZPC_MISC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_TMU_SUB_IPCLKPORT_PCLK, "gout_blk_misc_uid_tmu_sub_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_TMU_SUB_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_TMU_TOP_IPCLKPORT_PCLK, "gout_blk_misc_uid_tmu_top_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_TMU_TOP_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK, "clk_blk_misc_uid_otp_con_bira_ipclkport_i_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_I_OSCCLK, "clk_blk_misc_uid_otp_con_bisr_ipclkport_i_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_I_OSCCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK, "clk_blk_misc_uid_otp_con_top_ipclkport_i_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_PCLK, "gout_blk_misc_uid_otp_con_bisr_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_OTP_CON_BISR_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_DIT_IPCLKPORT_ICLKL2A, "gout_blk_misc_uid_dit_ipclkport_iclkl2a", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_DIT_IPCLKPORT_ICLKL2A, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_AXI_MI_P_MISC_CU_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_axi_mi_p_misc_cu_ipclkport_i_clk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_P_MISC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_ACEL_SI_D_MISC_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_acel_si_d_misc_ipclkport_i_clk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_ACEL_SI_D_MISC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCD_IPCLKPORT_CLK, "gout_blk_misc_uid_rstnsync_clk_misc_nocd_ipclkport_clk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCD_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_PDMA0_IPCLKPORT_ACLK, "gout_blk_misc_uid_pdma0_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_PDMA0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_ACLK, "gout_blk_misc_uid_ppmu_misc_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_PCLK, "gout_blk_misc_uid_ppmu_misc_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_PPMU_MISC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_ACLK, "gout_blk_misc_uid_qe_dit_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_PCLK, "gout_blk_misc_uid_qe_dit_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_DIT_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_ACLK, "gout_blk_misc_uid_qe_pdma0_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_PCLK, "gout_blk_misc_uid_qe_pdma0_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_PDMA0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_MISC_CMU_MISC_IPCLKPORT_PCLK, "clk_blk_misc_uid_misc_cmu_misc_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_MISC_CMU_MISC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_ACLK, "gout_blk_misc_uid_qe_rtic_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_PCLK, "gout_blk_misc_uid_qe_rtic_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_RTIC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_ACLK, "gout_blk_misc_uid_qe_spdma0_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_PCLK, "gout_blk_misc_uid_qe_spdma0_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SPDMA0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_PCLK, "gout_blk_misc_uid_qe_sss_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_ACLK, "gout_blk_misc_uid_rtic_ipclkport_i_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_PCLK, "gout_blk_misc_uid_rtic_ipclkport_i_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_RTIC_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SPDMA0_IPCLKPORT_ACLK, "gout_blk_misc_uid_spdma0_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SPDMA0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_PCLK, "gout_blk_misc_uid_sss_ipclkport_i_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_PCLK, "gout_blk_misc_uid_ssmt_sss_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_GPC_MISC_IPCLKPORT_PCLK, "gout_blk_misc_uid_gpc_misc_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_GPC_MISC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_AD_APB_DIT_IPCLKPORT_PCLKM, "gout_blk_misc_uid_ad_apb_dit_ipclkport_pclkm", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_AD_APB_DIT_IPCLKPORT_PCLKM, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_ADM_AHB_G_SSS_IPCLKPORT_HCLKM, "gout_blk_misc_uid_adm_ahb_g_sss_ipclkport_hclkm", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_ADM_AHB_G_SSS_IPCLKPORT_HCLKM, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_AD_APB_PUF_IPCLKPORT_PCLKM, "gout_blk_misc_uid_ad_apb_puf_ipclkport_pclkm", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_AD_APB_PUF_IPCLKPORT_PCLKM, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_ast_mi_l_icc_cluster0_gic_cu_ipclkport_i_clk", "dout_clk_misc_gic",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_AXI_MI_ID_SSS_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_axi_mi_id_sss_ipclkport_i_clk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_ID_SSS_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_ast_si_l_iri_gic_cluster0_cd_ipclkport_i_clk", "dout_clk_misc_gic",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_AXI_SI_ID_SSS_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_axi_si_id_sss_ipclkport_i_clk", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_SI_ID_SSS_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_PUF_IPCLKPORT_I_CLK, "gout_blk_misc_uid_puf_ipclkport_i_clk", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_PUF_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_ACLK, "gout_blk_misc_uid_qe_sss_ipclkport_aclk", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_QE_SSS_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_SSS_IPCLKPORT_CLK, "gout_blk_misc_uid_rstnsync_clk_misc_sss_ipclkport_clk", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_RSTNSYNC_CLK_MISC_SSS_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_ACLK, "gout_blk_misc_uid_sss_ipclkport_i_aclk", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSS_IPCLKPORT_I_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_XIU_D_MISC_IPCLKPORT_ACLK, "gout_blk_misc_uid_xiu_d_misc_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_XIU_D_MISC_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SYSMMU_MISC_IPCLKPORT_CLK_S2, "gout_blk_misc_uid_sysmmu_misc_ipclkport_clk_s2", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSMMU_MISC_IPCLKPORT_CLK_S2, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SYSMMU_SSS_IPCLKPORT_CLK_S1, "gout_blk_misc_uid_sysmmu_sss_ipclkport_clk_s1", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SYSMMU_SSS_IPCLKPORT_CLK_S1, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_LH_AXI_MI_P_GIC_CU_IPCLKPORT_I_CLK, "gout_blk_misc_uid_lh_axi_mi_p_gic_cu_ipclkport_i_clk", "dout_clk_misc_gic",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_LH_AXI_MI_P_GIC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_ACLK, "gout_blk_misc_uid_ssmt_sss_ipclkport_aclk", "mout_clkcmu_misc_sss_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SSS_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_ACLK, "gout_blk_misc_uid_ssmt_rtic_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_PCLK, "gout_blk_misc_uid_ssmt_rtic_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_RTIC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_ACLK, "gout_blk_misc_uid_ssmt_spdma0_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_PCLK, "gout_blk_misc_uid_ssmt_spdma0_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_SPDMA0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_ACLK, "gout_blk_misc_uid_ssmt_pdma0_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_PCLK, "gout_blk_misc_uid_ssmt_pdma0_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_PDMA0_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_ACLK, "gout_blk_misc_uid_ssmt_dit_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_PCLK, "gout_blk_misc_uid_ssmt_dit_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_GOUT_BLK_MISC_UID_SSMT_DIT_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_LH_IPCLKPORT_CLK, "clk_blk_misc_uid_rstnsync_clk_misc_gic_lh_ipclkport_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_GIC_LH_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_LH_IPCLKPORT_CLK, "clk_blk_misc_uid_rstnsync_clk_misc_nocp_lh_ipclkport_clk", "dout_clk_misc_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_RSTNSYNC_CLK_MISC_NOCP_LH_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_LH_AST_MI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK, "clk_blk_misc_uid_lh_ast_mi_l_iri_gic_cluster0_cd_ipclkport_i_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_MI_L_IRI_GIC_CLUSTER0_CD_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_IPCLKPORT_I_CLK, "clk_blk_misc_uid_lh_ast_si_l_iri_gic_cluster0_ipclkport_i_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_SI_L_IRI_GIC_CLUSTER0_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_IPCLKPORT_I_CLK, "clk_blk_misc_uid_lh_ast_mi_l_icc_cluster0_gic_ipclkport_i_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_MI_L_ICC_CLUSTER0_GIC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_LH_AST_SI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK, "clk_blk_misc_uid_lh_ast_si_l_icc_cluster0_gic_cu_ipclkport_i_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AST_SI_L_ICC_CLUSTER0_GIC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SLH_AXI_MI_P_MISC_IPCLKPORT_I_CLK, "clk_blk_misc_uid_slh_axi_mi_p_misc_ipclkport_i_clk", "dout_clk_misc_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SLH_AXI_MI_P_MISC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_LH_AXI_SI_P_MISC_CU_IPCLKPORT_I_CLK, "clk_blk_misc_uid_lh_axi_si_p_misc_cu_ipclkport_i_clk", "dout_clk_misc_nocp_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AXI_SI_P_MISC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SPDMA1_IPCLKPORT_ACLK, "clk_blk_misc_uid_spdma1_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SPDMA1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_PCLK, "clk_blk_misc_uid_qe_pdma1_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_ACLK, "clk_blk_misc_uid_qe_pdma1_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_QE_PDMA1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_ACLK, "clk_blk_misc_uid_qe_spdma1_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_PCLK, "clk_blk_misc_uid_qe_spdma1_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_QE_SPDMA1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_ACLK, "clk_blk_misc_uid_ssmt_pdma1_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_PCLK, "clk_blk_misc_uid_ssmt_pdma1_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_PDMA1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_ACLK, "clk_blk_misc_uid_ssmt_spdma1_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_PCLK, "clk_blk_misc_uid_ssmt_spdma1_ipclkport_pclk", "dout_clk_misc_nocp",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SSMT_SPDMA1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_PDMA1_IPCLKPORT_ACLK, "clk_blk_misc_uid_pdma1_ipclkport_aclk", "mout_clkcmu_misc_noc_user",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_PDMA1_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_SLH_AXI_MI_P_GIC_IPCLKPORT_I_CLK, "clk_blk_misc_uid_slh_axi_mi_p_gic_ipclkport_i_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_SLH_AXI_MI_P_GIC_IPCLKPORT_I_CLK, 21, 0, 0),
	GATE(CLK_CLK_BLK_MISC_UID_LH_AXI_SI_P_GIC_CU_IPCLKPORT_I_CLK, "clk_blk_misc_uid_lh_axi_si_p_gic_cu_ipclkport_i_clk", "dout_clk_misc_gic_lh",
	     CLK_CON_GAT_CLK_BLK_MISC_UID_LH_AXI_SI_P_GIC_CU_IPCLKPORT_I_CLK, 21, 0, 0),
};

static const struct samsung_cmu_info misc_cmu_info __initconst = {
	.mux_clks		= misc_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(misc_mux_clks),
	.div_clks		= misc_div_clks,
	.nr_div_clks		= ARRAY_SIZE(misc_div_clks),
	.gate_clks		= misc_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(misc_gate_clks),
	.nr_clk_ids		= CLKS_NR_MISC,
	.clk_regs		= misc_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(misc_clk_regs),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.sysreg_clk_regs	= drcg_memclk_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(drcg_memclk_sysreg),
	.gate_dbg_offset	= GS201_GATE_DBG_OFFSET,
	.drcg_offset		= GS201_DRCG_EN_OFFSET,
	.memclk_offset		= GS201_MEMCLK_OFFSET,
	.option_offset		= MISC_CMU_MISC_CONTROLLER_OPTION,
};

static void __init gs201_cmu_misc_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &misc_cmu_info);
}

CLK_OF_DECLARE(gs201_cmu_misc, "google,gs201-cmu-misc",
	       gs201_cmu_misc_init);

/* ---- platform_driver: the CMUs of blocks that can be powered off ---------- */

/* ---- CMU_G3D ----------------------------------------------------------- */

/* Register Offset definitions for CMU_G3D (0x27f00000) */
#define PLL_LOCKTIME_PLL_G3D                             0x0004
#define PLL_LOCKTIME_PLL_G3D_L2                          0x0008
#define PLL_CON0_PLL_G3D                                 0x0100
#define PLL_CON1_PLL_G3D                                 0x0104
#define PLL_CON2_PLL_G3D                                 0x0108
#define PLL_CON3_PLL_G3D                                 0x010c
#define PLL_CON0_PLL_G3D_L2                              0x0140
#define PLL_CON1_PLL_G3D_L2                              0x0144
#define PLL_CON2_PLL_G3D_L2                              0x0148
#define PLL_CON3_PLL_G3D_L2                              0x014c
#define PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_COREGROUP_USER  0x0600
#define PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_STACKS_USER     0x0610
#define PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_TOP_USER        0x0620
#define PLL_CON0_MUX_CLKCMU_G3D_NOCD_USER                0x0630
#define PLL_CON0_MUX_CLKCMU_G3D_GLB_USER                 0x0640
#define PLL_CON0_MUX_CLKCMU_G3D_SWITCH_USER              0x0650
#define G3D_CMU_G3D_CONTROLLER_OPTION                    0x0800
#define G3D_EMBEDDED_CMU_G3D_CONTROLLER_OPTION           0x0804
#define CLK_CON_MUX_MUX_CLK_G3D_L2_GLB                   0x1000
#define CLK_CON_MUX_MUX_CLK_G3D_STACKS                   0x1004
#define CLK_CON_MUX_MUX_CLK_G3D_TOP                      0x1008
#define CLK_CON_DIV_CLK_G3D_ADD_CH_CLK                   0x1800
#define CLK_CON_DIV_DIV_CLK_G3D_L2_GLB                   0x1804
#define CLK_CON_DIV_DIV_CLK_G3D_NOCP                     0x1808
#define CLK_CON_DIV_DIV_CLK_G3D_NOCP_LH                  0x180c
#define CLK_CON_DIV_DIV_CLK_G3D_STACKS                   0x1810
#define CLK_CON_DIV_DIV_CLK_G3D_TOP                      0x1814
#define QCH_CON_ADD_APBIF_G3D_QCH                        0x302c
#define QCH_CON_ADM_AHB_G_GPU_QCH                        0x3030
#define QCH_CON_ASB_G3D_QCH_LH_D0_G3D                    0x3034
#define QCH_CON_ASB_G3D_QCH_LH_D1_G3D                    0x3038
#define QCH_CON_ASB_G3D_QCH_LH_D2_G3D                    0x303c
#define QCH_CON_ASB_G3D_QCH_LH_D3_G3D                    0x3040
#define QCH_CON_BUSIF_HPMG3D_QCH                         0x3044
#define QCH_CON_D_TZPC_G3D_QCH                           0x3048
#define QCH_CON_G3D_CMU_G3D_QCH                          0x304c
#define QCH_CON_GPC_G3D_QCH                              0x3050
#define QCH_CON_GPU_QCH                                  0x3054
#define QCH_CON_LH_AXI_MI_IP_G3D_QCH                     0x3058
#define QCH_CON_LH_AXI_MI_P_G3D_CU_QCH                   0x305c
#define QCH_CON_LH_AXI_SI_IP_G3D_QCH                     0x3060
#define QCH_CON_LH_AXI_SI_P_G3D_CU_QCH                   0x3064
#define QCH_CON_RSTNSYNC_CLK_G3D_DD_QCH                  0x3068
#define QCH_CON_SLH_AXI_MI_P_G3D_QCH                     0x306c
#define QCH_CON_SYSREG_G3D_QCH                           0x3070
#define QCH_CON_UASC_G3D_QCH                             0x3074

/*
 * The bootloader has set this CMU up, with automatic clock gating, and the ACPM
 * firmware sets the PLL rates. Only keep all of that over a power off. The order
 * matters: PLLs before the muxes that select them.
 */
static const unsigned long g3d_clk_regs[] __initconst = {
	CLK_CON_DIV_CLK_G3D_ADD_CH_CLK,
	CLK_CON_DIV_DIV_CLK_G3D_L2_GLB,
	CLK_CON_DIV_DIV_CLK_G3D_NOCP,
	CLK_CON_DIV_DIV_CLK_G3D_NOCP_LH,
	CLK_CON_DIV_DIV_CLK_G3D_STACKS,
	CLK_CON_DIV_DIV_CLK_G3D_TOP,
	CLK_CON_MUX_MUX_CLK_G3D_L2_GLB,
	CLK_CON_MUX_MUX_CLK_G3D_STACKS,
	CLK_CON_MUX_MUX_CLK_G3D_TOP,
	PLL_LOCKTIME_PLL_G3D,
	PLL_LOCKTIME_PLL_G3D_L2,
	PLL_CON1_PLL_G3D,
	PLL_CON1_PLL_G3D_L2,
	PLL_CON2_PLL_G3D,
	PLL_CON2_PLL_G3D_L2,
	PLL_CON3_PLL_G3D,
	PLL_CON3_PLL_G3D_L2,
	PLL_CON0_PLL_G3D,
	PLL_CON0_PLL_G3D_L2,
	PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_COREGROUP_USER,
	PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_STACKS_USER,
	PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_TOP_USER,
	PLL_CON0_MUX_CLKCMU_G3D_NOCD_USER,
	PLL_CON0_MUX_CLKCMU_G3D_GLB_USER,
	PLL_CON0_MUX_CLKCMU_G3D_SWITCH_USER,
	QCH_CON_ADD_APBIF_G3D_QCH,
	QCH_CON_ADM_AHB_G_GPU_QCH,
	QCH_CON_ASB_G3D_QCH_LH_D0_G3D,
	QCH_CON_ASB_G3D_QCH_LH_D1_G3D,
	QCH_CON_ASB_G3D_QCH_LH_D2_G3D,
	QCH_CON_ASB_G3D_QCH_LH_D3_G3D,
	QCH_CON_BUSIF_HPMG3D_QCH,
	QCH_CON_D_TZPC_G3D_QCH,
	QCH_CON_G3D_CMU_G3D_QCH,
	QCH_CON_GPC_G3D_QCH,
	QCH_CON_GPU_QCH,
	QCH_CON_LH_AXI_MI_IP_G3D_QCH,
	QCH_CON_LH_AXI_MI_P_G3D_CU_QCH,
	QCH_CON_LH_AXI_SI_IP_G3D_QCH,
	QCH_CON_LH_AXI_SI_P_G3D_CU_QCH,
	QCH_CON_RSTNSYNC_CLK_G3D_DD_QCH,
	QCH_CON_SLH_AXI_MI_P_G3D_QCH,
	QCH_CON_SYSREG_G3D_QCH,
	QCH_CON_UASC_G3D_QCH,
	G3D_CMU_G3D_CONTROLLER_OPTION,
	G3D_EMBEDDED_CMU_G3D_CONTROLLER_OPTION,
};

/* No clock gating by the power controller while the domain goes down */
static const struct samsung_clk_reg_dump g3d_suspend_regs[] = {
	{ G3D_CMU_G3D_CONTROLLER_OPTION, 0xf0000000 },
};

static const struct samsung_pll_clock g3d_pll_clks[] __initconst = {
	PLL(pll_0518x, CLK_FOUT_G3D_PLL, "fout_g3d_pll", "oscclk",
	    PLL_LOCKTIME_PLL_G3D, PLL_CON3_PLL_G3D, NULL),
	PLL(pll_0518x, CLK_FOUT_G3D_L2_PLL, "fout_g3d_l2_pll", "oscclk",
	    PLL_LOCKTIME_PLL_G3D_L2, PLL_CON3_PLL_G3D_L2, NULL),
};

/* List of parent clocks for Muxes in CMU_G3D */
PNAME(mout_clkcmu_g3d_switch_user_p) = { "oscclk", "clkcmu_g3d_switch" };
PNAME(mout_clkcmu_g3d_glb_user_p) = { "oscclk", "clkcmu_g3d_glb" };
PNAME(mout_clkcmu_g3d_nocd_user_p) = { "oscclk", "clkcmu_g3d_nocd" };
PNAME(mout_clk_g3d_stacks_p) = { "fout_g3d_pll", "mout_clkcmu_g3d_switch_user" };
PNAME(mout_clk_g3d_l2_glb_p) = { "fout_g3d_l2_pll", "mout_clkcmu_g3d_glb_user" };
PNAME(mout_clk_g3d_top_p) = { "mout_clk_g3d_stacks", "mout_clkcmu_g3d_nocd_user", "mout_clk_g3d_l2_glb", "oscclk" };

static const struct samsung_mux_clock g3d_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_G3D_SWITCH_USER, "mout_clkcmu_g3d_switch_user", mout_clkcmu_g3d_switch_user_p,
	    PLL_CON0_MUX_CLKCMU_G3D_SWITCH_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_G3D_GLB_USER, "mout_clkcmu_g3d_glb_user", mout_clkcmu_g3d_glb_user_p,
	    PLL_CON0_MUX_CLKCMU_G3D_GLB_USER, 4, 1),
	MUX(CLK_MOUT_CLKCMU_G3D_NOCD_USER, "mout_clkcmu_g3d_nocd_user", mout_clkcmu_g3d_nocd_user_p,
	    PLL_CON0_MUX_CLKCMU_G3D_NOCD_USER, 4, 1),
	MUX(CLK_MOUT_CLK_G3D_STACKS, "mout_clk_g3d_stacks", mout_clk_g3d_stacks_p,
	    CLK_CON_MUX_MUX_CLK_G3D_STACKS, 0, 1),
	MUX(CLK_MOUT_CLK_G3D_L2_GLB, "mout_clk_g3d_l2_glb", mout_clk_g3d_l2_glb_p,
	    CLK_CON_MUX_MUX_CLK_G3D_L2_GLB, 0, 1),
	MUX(CLK_MOUT_CLK_G3D_TOP, "mout_clk_g3d_top", mout_clk_g3d_top_p,
	    CLK_CON_MUX_MUX_CLK_G3D_TOP, 0, 2),
};

static const struct samsung_div_clock g3d_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLK_G3D_STACKS, "dout_clk_g3d_stacks", "mout_clk_g3d_stacks",
	    CLK_CON_DIV_DIV_CLK_G3D_STACKS, 0, 3),
	DIV(CLK_DOUT_CLK_G3D_L2_GLB, "dout_clk_g3d_l2_glb", "mout_clk_g3d_l2_glb",
	    CLK_CON_DIV_DIV_CLK_G3D_L2_GLB, 0, 3),
	DIV(CLK_DOUT_CLK_G3D_TOP, "dout_clk_g3d_top", "mout_clk_g3d_top",
	    CLK_CON_DIV_DIV_CLK_G3D_TOP, 0, 3),
};

static const struct samsung_cmu_info g3d_cmu_info __initconst = {
	.pll_clks		= g3d_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(g3d_pll_clks),
	.mux_clks		= g3d_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(g3d_mux_clks),
	.div_clks		= g3d_div_clks,
	.nr_div_clks		= ARRAY_SIZE(g3d_div_clks),
	.nr_clk_ids		= CLKS_NR_G3D,
	.clk_regs		= g3d_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(g3d_clk_regs),
	.suspend_regs		= g3d_suspend_regs,
	.nr_suspend_regs	= ARRAY_SIZE(g3d_suspend_regs),
};

static int __init gs201_cmu_probe(struct platform_device *pdev)
{
	return exynos_arm64_register_cmu_pm(pdev, true);
}

static const struct of_device_id gs201_cmu_of_match[] = {
	{
		.compatible = "google,gs201-cmu-disp",
		.data = &disp_cmu_info,
	}, {
		.compatible = "google,gs201-cmu-dpu",
		.data = &dpu_cmu_info,
	}, {
		.compatible = "google,gs201-cmu-g3d",
		.data = &g3d_cmu_info,
	}, {
	},
};

static const struct dev_pm_ops gs201_cmu_pm_ops = {
	RUNTIME_PM_OPS(exynos_arm64_cmu_suspend, exynos_arm64_cmu_resume, NULL)
	LATE_SYSTEM_SLEEP_PM_OPS(pm_runtime_force_suspend, pm_runtime_force_resume)
};

static struct platform_driver gs201_cmu_driver __refdata = {
	.driver	= {
		.name = "gs201-cmu",
		.of_match_table = gs201_cmu_of_match,
		.suppress_bind_attrs = true,
		.pm = pm_ptr(&gs201_cmu_pm_ops),
	},
	.probe = gs201_cmu_probe,
};

static int __init gs201_cmu_init(void)
{
	return platform_driver_register(&gs201_cmu_driver);
}
core_initcall(gs201_cmu_init);
