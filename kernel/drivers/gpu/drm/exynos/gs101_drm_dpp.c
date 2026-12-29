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
#include <linux/pm_runtime.h>

#include "exynos_drm_drv.h"
#include "gs101_drm_decon.h"

struct gs101_dpp {
	struct device *dev;
	void __iomem *dma;
	void __iomem *dpp;
	struct clk_bulk_data *clks;
	int num_clks;
	int irq;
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

/* One layer, 32 bits per pixel, not scaled. The window does not use its alpha. */
void gs101_dpp_setup(struct gs101_dpp *dpp, unsigned int width, unsigned int height)
{
	writel(FIELD_PREP(IN_CTRL_ALPHA, 0xff) | FIELD_PREP(IN_CTRL_IC_MAX, 0x40) |
	       FIELD_PREP(IN_CTRL_FORMAT, IN_CTRL_FORMAT_BGRA8888),
	       dpp->dma + RDMA_IN_CTRL_0);
	writel(RDMA_SIZE(width, height), dpp->dma + RDMA_IMG_SIZE);
	/* several frames, downstream value for the fastest bus clock */
	writel(FIELD_PREP(DEADLOCK_CTRL_NUM, 630000 * 51) | DEADLOCK_CTRL_EN,
	       dpp->dma + RDMA_DEADLOCK_CTRL);

	writel(IO_CON_PIXEL_ALPHA, dpp->dpp + DPP_COM_IO_CON);
	writel(RDMA_SIZE(width, height), dpp->dpp + DPP_COM_IMG_SIZE);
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
				     DL_FLAG_AUTOREMOVE_CONSUMER |
				     DL_FLAG_PM_RUNTIME))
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
	int ret;

	dpp = devm_kzalloc(dev, sizeof(*dpp), GFP_KERNEL);
	if (!dpp)
		return -ENOMEM;

	dpp->dev = dev;

	dpp->dma = devm_platform_ioremap_resource_byname(pdev, "dma");
	if (IS_ERR(dpp->dma))
		return PTR_ERR(dpp->dma);

	dpp->dpp = devm_platform_ioremap_resource_byname(pdev, "dpp");
	if (IS_ERR(dpp->dpp))
		return PTR_ERR(dpp->dpp);

	ret = devm_clk_bulk_get_all(dev, &dpp->clks);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to get clocks\n");
	dpp->num_clks = ret;

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
	if (ret)
		return dev_err_probe(dev, ret, "no usable DMA configuration\n");

	dpp->irq = platform_get_irq_byname(pdev, "dma");
	if (dpp->irq < 0)
		return dpp->irq;

	platform_set_drvdata(pdev, dpp);

	/* it reads the splash screen; the DECON keeps it on from its probe on */
	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return ret;

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return dev_err_probe(dev, ret, "failed to resume\n");

	ret = devm_request_irq(dev, dpp->irq, gs101_dpp_dma_irq, 0, dev_name(dev), dpp);
	pm_runtime_put(dev);
	if (ret)
		return dev_err_probe(dev, ret, "failed to request the DMA irq\n");

	return 0;
}

static int gs101_dpp_runtime_suspend(struct device *dev)
{
	struct gs101_dpp *dpp = dev_get_drvdata(dev);

	writel(RDMA_IRQ_PEND_MASK, dpp->dma + RDMA_IRQ);
	synchronize_irq(dpp->irq);
	clk_bulk_disable_unprepare(dpp->num_clks, dpp->clks);

	return 0;
}

static int gs101_dpp_runtime_resume(struct device *dev)
{
	struct gs101_dpp *dpp = dev_get_drvdata(dev);
	int ret;

	ret = clk_bulk_prepare_enable(dpp->num_clks, dpp->clks);
	if (ret)
		return ret;

	/* clear old interrupts, then all sources unmasked */
	writel(RDMA_IRQ_PEND_MASK, dpp->dma + RDMA_IRQ);
	writel(RDMA_IRQ_EN, dpp->dma + RDMA_IRQ);

	return 0;
}

static const struct dev_pm_ops gs101_dpp_pm_ops = {
	RUNTIME_PM_OPS(gs101_dpp_runtime_suspend, gs101_dpp_runtime_resume, NULL)
	SYSTEM_SLEEP_PM_OPS(pm_runtime_force_suspend, pm_runtime_force_resume)
};

static const struct of_device_id gs101_dpp_of_match[] = {
	{ .compatible = "google,gs201-dpp" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs101_dpp_of_match);

struct platform_driver gs101_dpp_driver = {
	.probe = gs101_dpp_probe,
	.driver = {
		.name = "gs101-dpp",
		.of_match_table = gs101_dpp_of_match,
		.pm = pm_ptr(&gs101_dpp_pm_ops),
	},
};
