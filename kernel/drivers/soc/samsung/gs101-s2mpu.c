// SPDX-License-Identifier: GPL-2.0-only
/*
 * Google gs101/gs201 stage 2 memory protection unit (S2MPU)
 *
 * An S2MPU sits between a group of DMA masters and the memory. It is meant for a
 * hypervisor and blocks everything after its power domain has been turned on.
 * There is no hypervisor using it here, so let all accesses pass. The DMA masters
 * reference it as their access controller, which makes it resume before them.
 */

#include <linux/io.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#define S2MPU_CTRL0			0x0
#define CTRL0_ENABLE			BIT(0)

static int gs101_s2mpu_runtime_resume(struct device *dev)
{
	void __iomem *base = dev_get_drvdata(dev);

	writel(readl(base + S2MPU_CTRL0) & ~CTRL0_ENABLE, base + S2MPU_CTRL0);

	return 0;
}

static int gs101_s2mpu_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	void __iomem *base;
	int ret;

	base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(base))
		return PTR_ERR(base);

	platform_set_drvdata(pdev, base);

	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return ret;

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return dev_err_probe(dev, ret, "failed to resume\n");

	pm_runtime_put(dev);

	return 0;
}

static const struct dev_pm_ops gs101_s2mpu_pm_ops = {
	RUNTIME_PM_OPS(NULL, gs101_s2mpu_runtime_resume, NULL)
	LATE_SYSTEM_SLEEP_PM_OPS(pm_runtime_force_suspend, pm_runtime_force_resume)
};

static const struct of_device_id gs101_s2mpu_of_match[] = {
	{ .compatible = "google,gs101-s2mpu" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs101_s2mpu_of_match);

static struct platform_driver gs101_s2mpu_driver = {
	.probe = gs101_s2mpu_probe,
	.driver = {
		.name = "gs101-s2mpu",
		.of_match_table = gs101_s2mpu_of_match,
		.pm = pm_ptr(&gs101_s2mpu_pm_ops),
	},
};
module_platform_driver(gs101_s2mpu_driver);

MODULE_AUTHOR("Nekkochan <nekkochan0x0007@proton.me>");
MODULE_DESCRIPTION("Google gs101/gs201 S2MPU driver");
MODULE_LICENSE("GPL");
