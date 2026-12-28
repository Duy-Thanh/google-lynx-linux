// SPDX-License-Identifier: GPL-2.0-only
/*
 * Google gs101/gs201 Display Pre-Processor (DPP)
 *
 * Each DPP reads one layer from memory and feeds it to a DECON window.
 *
 * The bootloader leaves DPP0 scanning out its splash screen. This driver takes
 * over the interrupts and the buffer; the size and format of the layer stay as
 * the bootloader set them.
 */

#include <linux/bitfield.h>
#include <linux/clk.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include "exynos_drm_drv.h"
#include "gs101_drm_decon.h"

struct gs101_dpp {
	struct device *dev;
	void __iomem *dma;
	struct clk_bulk_data *clks;
	int num_clks;
};

/* The new buffer is used once the DECON takes over its shadow registers. */
void gs101_dpp_set_buffer(struct gs101_dpp *dpp, dma_addr_t addr,
			  unsigned int buf_width, unsigned int buf_height,
			  unsigned int x, unsigned int y)
{
	writel(RDMA_SIZE(buf_width, buf_height), dpp->dma + RDMA_SRC_SIZE);
	writel(RDMA_SIZE(x, y), dpp->dma + RDMA_SRC_OFFSET);
	writel(lower_32_bits(addr), dpp->dma + RDMA_BASEADDR_Y8);
}

/* Size of the layer, as set up by the bootloader. */
void gs101_dpp_get_size(struct gs101_dpp *dpp, unsigned int *width,
			unsigned int *height)
{
	u32 val = readl(dpp->dma + RDMA_IMG_SIZE);

	*width = FIELD_GET(RDMA_SIZE_WIDTH, val);
	*height = FIELD_GET(RDMA_SIZE_HEIGHT, val);
}

struct device *gs101_dpp_dma_dev(struct gs101_dpp *dpp)
{
	return dpp->dev;
}

struct gs101_dpp *gs101_dpp_get(struct device *consumer, struct device_node *np)
{
	struct platform_device *pdev = of_find_device_by_node(np);
	struct gs101_dpp *dpp;

	if (!pdev)
		return ERR_PTR(-EPROBE_DEFER);

	dpp = platform_get_drvdata(pdev);
	if (!dpp || !device_link_add(consumer, &pdev->dev,
				     DL_FLAG_AUTOREMOVE_CONSUMER))
		dpp = ERR_PTR(-EPROBE_DEFER);

	put_device(&pdev->dev);

	return dpp;
}

static irqreturn_t gs101_dpp_dma_irq(int irq, void *data)
{
	struct gs101_dpp *dpp = data;
	u32 val = readl(dpp->dma + RDMA_IRQ);
	u32 pend = val & RDMA_IRQ_PEND_MASK;

	if (!pend)
		return IRQ_NONE;

	/* write 1 to clear, the enable and mask bits keep their value */
	writel(val, dpp->dma + RDMA_IRQ);

	if (pend & RDMA_IRQ_ERRORS)
		dev_err_ratelimited(dpp->dev, "DMA error, irq status %#x\n", val);

	return IRQ_HANDLED;
}

static int gs101_dpp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gs101_dpp *dpp;
	int irq, ret;

	dpp = devm_kzalloc(dev, sizeof(*dpp), GFP_KERNEL);
	if (!dpp)
		return -ENOMEM;

	dpp->dev = dev;

	dpp->dma = devm_platform_ioremap_resource_byname(pdev, "dma");
	if (IS_ERR(dpp->dma))
		return PTR_ERR(dpp->dma);

	ret = devm_clk_bulk_get_all_enabled(dev, &dpp->clks);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to enable clocks\n");
	dpp->num_clks = ret;

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
	if (ret)
		return dev_err_probe(dev, ret, "no usable DMA configuration\n");

	irq = platform_get_irq_byname(pdev, "dma");
	if (irq < 0)
		return irq;

	/* clear what the bootloader left pending, keep the interrupt off */
	writel(RDMA_IRQ_PEND_MASK, dpp->dma + RDMA_IRQ);

	ret = devm_request_irq(dev, irq, gs101_dpp_dma_irq, 0, dev_name(dev), dpp);
	if (ret)
		return dev_err_probe(dev, ret, "failed to request the DMA irq\n");

	platform_set_drvdata(pdev, dpp);

	/* all sources unmasked */
	writel(RDMA_IRQ_EN, dpp->dma + RDMA_IRQ);

	return 0;
}

static void gs101_dpp_remove(struct platform_device *pdev)
{
	struct gs101_dpp *dpp = platform_get_drvdata(pdev);

	writel(RDMA_IRQ_PEND_MASK, dpp->dma + RDMA_IRQ);
}

static const struct of_device_id gs101_dpp_of_match[] = {
	{ .compatible = "google,gs201-dpp" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs101_dpp_of_match);

struct platform_driver gs101_dpp_driver = {
	.probe = gs101_dpp_probe,
	.remove = gs101_dpp_remove,
	.driver = {
		.name = "gs101-dpp",
		.of_match_table = gs101_dpp_of_match,
	},
};
