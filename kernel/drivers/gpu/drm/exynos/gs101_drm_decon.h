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

#define RDMA_SRC_SIZE			0x0010	/* of the whole buffer */
#define RDMA_SRC_OFFSET			0x0014
#define RDMA_IMG_SIZE			0x0018	/* of the layer */
#define RDMA_SIZE(w, h)			(((h) << 16) | (w))
#define RDMA_SIZE_WIDTH			GENMASK(13, 0)
#define RDMA_SIZE_HEIGHT		GENMASK(29, 16)
#define RDMA_BASEADDR_Y8		0x0040

#define RDMA_IRQ_ERRORS		(RDMA_IRQ_AXI_ADDR_ERR | RDMA_IRQ_LB_CONFLICT | \
				 RDMA_IRQ_MO_CONFLICT | RDMA_IRQ_FBC_ERR | \
				 RDMA_IRQ_CONFIG_ERR | RDMA_IRQ_READ_SLAVE_ERR | \
				 RDMA_IRQ_DEADLOCK)

struct gs101_dpp;

struct gs101_dpp *gs101_dpp_get(struct device *consumer, struct device_node *np);
struct device *gs101_dpp_dma_dev(struct gs101_dpp *dpp);
void gs101_dpp_get_size(struct gs101_dpp *dpp, unsigned int *width,
			unsigned int *height);
void gs101_dpp_set_buffer(struct gs101_dpp *dpp, dma_addr_t addr,
			  unsigned int buf_width, unsigned int buf_height,
			  unsigned int x, unsigned int y);

#endif /* _GS101_DRM_DECON_H_ */
