/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Google gs101/gs201 DECON and DPP registers
 *
 * Register layout from the Google downstream display driver (cal_9845).
 */

#ifndef _GS101_DRM_DECON_H_
#define _GS101_DRM_DECON_H_

#include <linux/bits.h>
#include <linux/types.h>

struct device;
struct device_node;
struct drm_bridge;
struct drm_dsc_config;

/* DECON main */
#define DECON_VERSION			0x0000
#define DECON_FRAME_COUNT		0x0004
#define DECON_GLOBAL_CON		0x0020
#define GLOBAL_CON_CMD_MODE		BIT(8)
#define GLOBAL_CON_RUN_STATUS		BIT(4)
#define GLOBAL_CON_DECON_EN		BIT(1)
#define GLOBAL_CON_DECON_EN_F		BIT(0)

/* Hardware trigger: a frame starts at the tearing effect signal of the panel */
#define DECON_TRIG_CON			0x0030
#define TRIG_CON_HW_TRIG_MASK		BIT(4)
#define TRIG_CON_HW_TRIG_EN		BIT(0)

/* Shadow register update, taken over at the next frame start */
#define DECON_SHD_REG_UP_REQ		0x0050
#define SHD_REG_UP_REQ_GLOBAL		BIT(31)
#define SHD_REG_UP_REQ_CMP		BIT(20)
#define SHD_REG_UP_REQ_WINS		GENMASK(5, 0)

/* Blended layers -> DSC encoders -> output FIFO -> DSIM interface */
#define DECON_DATA_PATH_CON_0		0x0200
#define DATA_PATH_COMP_OUTIF		GENMASK(7, 0)
#define DATA_PATH_DSCC			BIT(7)	/* both encoders share a line */
#define DATA_PATH_DSC1			BIT(5)
#define DATA_PATH_DSC0			BIT(4)
#define DATA_PATH_DSI0			BIT(0)
#define DECON_SRAM_EN_OF_PRI_0		0x0210
#define DECON_SRAM_EN_OF_PRI_1		0x0214
#define DECON_SRAM_EN_OF_SEC_0		0x0218
#define SRAM_EN_0_TO_3			0x1111
#define DECON_BLD_BG_IMG_SIZE		0x0220
#define DECON_OF_SIZE_0			0x0290
#define DECON_OF_SIZE_1			0x0294
#define DECON_OF_SIZE_2			0x0298	/* of a compressed slice */
#define DECON_SIZE(w, h)		(((h) << 16) | (w))
#define DECON_OF_TH_TYPE		0x029c
#define OF_TH_1H			5

/* Common to the main interrupt enable and pending registers */
#define DECON_INT_EN			0x0060
#define DECON_INT_PEND			0x0070
#define INT_FRAME_DONE			BIT(13)
#define INT_FRAME_START			BIT(12)
#define INT_EXTRA			BIT(4)
#define INT_EN				BIT(0)	/* enable register only */

/* Common to the extra interrupt enable and pending registers */
#define DECON_INT_EN_EXTRA		0x0064
#define DECON_INT_PEND_EXTRA		0x0074
#define INT_EXTRA_RESOURCE_CONFLICT	BIT(4)
#define INT_EXTRA_TIME_OUT		BIT(0)

/* DECON win: six windows */
#define WIN_FUNC_CON_0(n)		((n) * 0x1000 + 0x0004)
#define WIN_FUNC_COPY			BIT(8)
#define WIN_ALPHA_MULT_AF		BIT(1)
#define WIN_START_POSITION(n)		((n) * 0x1000 + 0x000c)
#define WIN_END_POSITION(n)		((n) * 0x1000 + 0x0010)
#define WIN_START_TIME_CON(n)		((n) * 0x1000 + 0x001c)

/* DECON wincon */
#define WINCON(n)			((n) * 0x1000)
#define WINCON_CHANNEL			GENMASK(6, 4)
#define WINCON_EN			BIT(0)

/* DECON sub: DSC encoders and DSIM interfaces */
#define DSC_CONTROL_0(n)		((n) * 0x1000 + 0x0000)
#define DSC_CLOCK_GATING		GENMASK(3, 1)
#define DSC_CONTROL_1(n)		((n) * 0x1000 + 0x0004)
#define DSC_BYTE_SWAP			BIT(9)
#define DSC_FLATNESS_DET_TH		GENMASK(7, 4)
#define DSC_SLICE_MODE_CH		BIT(1)	/* one slice per encoder */
#define DSC_CONTROL_3(n)		((n) * 0x1000 + 0x000c)
#define DSC_REMAINDER			GENMASK(13, 12)
#define DSC_GRPCNTLINE			GENMASK(10, 0)
#define DSC_PPS(n, i)			((n) * 0x1000 + 0x0020 + (i) * 4)
#define DSC_NUM_PPS_REGS		22
#define DSIMIF_SEL(n)			(0x8000 + (n) * 0x1000)
#define DSIMIF_SEL_DSIM0		0
#define DSIMIF_SEL_NONE			4

/* DPP: read DMA */
#define RDMA_IRQ			0x0004
#define RDMA_IRQ_PEND_MASK		(0x7fb << 16)
#define RDMA_IRQ_AXI_ADDR_ERR		BIT(26)
#define RDMA_IRQ_LB_CONFLICT		BIT(25)
#define RDMA_IRQ_MO_CONFLICT		BIT(24)
#define RDMA_IRQ_FBC_ERR		BIT(23)
#define RDMA_IRQ_RECOVERY		BIT(22)
#define RDMA_IRQ_CONFIG_ERR		BIT(21)
#define RDMA_IRQ_READ_SLAVE_ERR		BIT(19)
#define RDMA_IRQ_DEADLOCK		BIT(17)
#define RDMA_IRQ_FRAME_DONE		BIT(16)
#define RDMA_IRQ_MASK			(0x7fb << 1)
#define RDMA_IRQ_EN			BIT(0)

#define RDMA_IN_CTRL_0			0x0008
#define IN_CTRL_ALPHA			GENMASK(31, 24)
#define IN_CTRL_IC_MAX			GENMASK(23, 16)
#define IN_CTRL_FORMAT			GENMASK(13, 8)
#define IN_CTRL_FORMAT_BGRA8888		0

#define RDMA_SRC_SIZE			0x0010	/* of the whole buffer */
#define RDMA_SRC_OFFSET			0x0014
#define RDMA_IMG_SIZE			0x0018	/* of the layer */
#define RDMA_SIZE(w, h)			(((h) << 16) | (w))
#define RDMA_SIZE_WIDTH			GENMASK(13, 0)
#define RDMA_SIZE_HEIGHT		GENMASK(29, 16)
#define RDMA_BASEADDR_Y8		0x0040
#define RDMA_DEADLOCK_CTRL		0x0100
#define DEADLOCK_CTRL_NUM		GENMASK(31, 1)
#define DEADLOCK_CTRL_EN		BIT(0)

/* DPP: post processing */
#define DPP_COM_IO_CON			0x0038
#define IO_CON_PIXEL_ALPHA		BIT(7)
#define DPP_COM_IMG_SIZE		0x003c

#define RDMA_IRQ_ERRORS		(RDMA_IRQ_AXI_ADDR_ERR | RDMA_IRQ_LB_CONFLICT | \
				 RDMA_IRQ_MO_CONFLICT | RDMA_IRQ_FBC_ERR | \
				 RDMA_IRQ_CONFIG_ERR | RDMA_IRQ_READ_SLAVE_ERR | \
				 RDMA_IRQ_DEADLOCK)

struct gs101_dpp;

struct gs101_dpp *gs101_dpp_get(struct device *consumer, struct device_node *np);
struct device *gs101_dpp_dma_dev(struct gs101_dpp *dpp);
void gs101_dpp_setup(struct gs101_dpp *dpp, unsigned int width, unsigned int height);
void gs101_dpp_get_size(struct gs101_dpp *dpp, unsigned int *width,
			unsigned int *height);
void gs101_dpp_set_buffer(struct gs101_dpp *dpp, dma_addr_t addr,
			  unsigned int buf_width, unsigned int buf_height,
			  unsigned int x, unsigned int y);

const struct drm_dsc_config *gs101_dsim_get_dsc(struct drm_bridge *bridge);

#endif /* _GS101_DRM_DECON_H_ */
