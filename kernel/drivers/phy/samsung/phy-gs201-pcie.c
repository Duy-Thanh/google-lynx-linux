// SPDX-License-Identifier: GPL-2.0-only
/*
 * PCIe PHY of the Google gs201 (Tensor G2) SoC
 *
 * The PHY has a PMA with one common part and two lanes, and a PCS. Its resets
 * are in the sub controller of the PCIe controller. Register values are from
 * the downstream driver, there is no public documentation.
 */

#include <linux/bits.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/regulator/consumer.h>
#include <linux/soc/samsung/exynos-pmu.h>
#include <linux/soc/samsung/exynos-regs-pmu.h>

/* PMA */
#define GS201_PMA_LANES			2
#define GS201_PMA_LANE_STRIDE		0x800
#define GS201_PMA_INPUT_CLK		0x0d8
#define GS201_PMA_INPUT_CLK_INIT	0x28
#define GS201_PMA_PLL_STATUS		0x3f0
#define GS201_PMA_PLL_LOCKED		BIT(3)
#define GS201_PMA_ENABLE		0x400
#define GS201_PMA_ENABLE_EN		BIT(7)
#define GS201_PMA_XO_CTRL		0x5d0
#define GS201_PMA_XO_CTRL_SET		BIT(4)
#define GS201_PMA_XO_CTRL_CLR		BIT(3)
#define GS201_PMA_AFC_MODE		0xbf4
#define GS201_PMA_AFC_MODE_RESTART	0x4
#define GS201_PMA_OC_STATUS		0xde8
#define GS201_PMA_OC_DONE		GENMASK(3, 0)

/* PCS, lane 0 */
#define GS201_PCS_BIFURCATION		0x004
#define GS201_PCS_CLK_CTRL		0x008
#define GS201_PCS_CLK_CTRL_GLITCH	BIT(7)
#define GS201_PCS_CLK_CTRL_L12_GATE	GENMASK(5, 4)
#define GS201_PCS_L2_POWER		0x150
#define GS201_PCS_RC_POWER		0x154
#define GS201_PCS_L2_DELAY		0x170
#define GS201_PCS_RATE_CTRL		0x184
#define GS201_PCS_RATE_CTRL_EN		0xb0
#define GS201_PCS_BIAS_DELAY		0x190

/* Resets, 0 = in reset */
#define GS201_RST_CMN			0x0
#define GS201_RST_INIT			0x4
#define GS201_RST_PORT			0x8

#define GS201_LOCK_TIMEOUT_US		10000

/* PMA, all lanes */
static const struct reg_sequence gs201_pcie_pma_common[] = {
	{ 0x018, 0x50 }, { 0x048, 0x33 }, { 0x068, 0x01 },
	{ 0x070, 0x12 }, { 0x08c, 0x00 }, { 0x090, 0x21 },
	{ 0x0b0, 0x14 }, { 0x0b8, 0x50 }, { 0x0e0, 0x51 },
	{ 0x100, 0x00 }, { 0x104, 0x80 }, { 0x140, 0x38 },
	{ 0x180, 0xa4 }, { 0x188, 0x03 }, { 0x2a8, 0x38 },
	{ 0x2e4, 0x12 }, { 0x400, 0x80 }, { 0x408, 0x20 },
	{ 0x550, 0x00 }, { 0x5a8, 0x00 }, { 0x5ec, 0xff },
	{ 0x458, 0x02 }, { 0x5b0, 0x34 }, { 0x450, 0x20 },
	{ 0x0ac, 0x34 }, { 0x0b4, 0x34 }, { 0x0e0, 0x50 },
	{ 0x0f4, 0x00 }, { 0x0f8, 0x08 }, { 0x104, 0xa0 },
	{ 0x11c, 0x19 }, { 0x124, 0x17 }, { 0x220, 0x41 },
};

/*
 * PMA, per lane (stride GS201_PMA_LANE_STRIDE). Several registers are written
 * twice, as in the downstream sequence: defaults first, then the RX tuning.
 */
static const struct reg_sequence gs201_pcie_pma_lane[] = {
	{ 0x82c, 0x08 }, { 0x830, 0x24 }, { 0x878, 0x80 },
	{ 0x894, 0x40 }, { 0x8c0, 0x00 }, { 0x8f4, 0x30 },
	{ 0x908, 0x05 }, { 0x90c, 0xe0 }, { 0x914, 0xd4 },
	{ 0x91c, 0xd3 }, { 0x920, 0xce }, { 0x924, 0x01 },
	{ 0x928, 0x35 }, { 0x92c, 0xba }, { 0x930, 0x41 },
	{ 0x934, 0x15 }, { 0x938, 0x13 }, { 0x93c, 0x4e },
	{ 0x948, 0x43 }, { 0x94c, 0xfc }, { 0x954, 0x10 },
	{ 0x958, 0x69 }, { 0x964, 0x40 }, { 0x9b4, 0xf6 },
	{ 0x9c0, 0x2d }, { 0x9c4, 0xb7 }, { 0x9cc, 0x3c },
	{ 0x9dc, 0x7e }, { 0xa40, 0x02 }, { 0xa70, 0x26 },
	{ 0xa74, 0x00 }, { 0xb40, 0x06 }, { 0xb44, 0x06 },
	{ 0xb48, 0x04 }, { 0xb4c, 0x03 }, { 0xb50, 0x03 },
	{ 0xb54, 0x03 }, { 0xb58, 0x03 }, { 0xb5c, 0x03 },
	{ 0xc10, 0x1b }, { 0xc44, 0x10 }, { 0xc48, 0x10 },
	{ 0xc4c, 0x10 }, { 0xc50, 0x10 }, { 0xc54, 0x02 },
	{ 0xc58, 0x02 }, { 0xc5c, 0x02 }, { 0xc60, 0x02 },
	{ 0xc6c, 0x02 }, { 0xc70, 0x02 }, { 0xca8, 0xe7 },
	{ 0xcac, 0x00 }, { 0xcb0, 0x0e }, { 0xccc, 0x1c },
	{ 0xcd4, 0x05 }, { 0xcd8, 0x77 }, { 0xcdc, 0x7a },
	{ 0xdb4, 0x2f }, { 0x8fc, 0x80 }, { 0x914, 0xf4 },
	{ 0x91c, 0xd3 }, { 0x920, 0xca }, { 0x928, 0x3d },
	{ 0x92c, 0xb8 }, { 0x930, 0x41 }, { 0x934, 0x17 },
	{ 0x93c, 0x4c }, { 0x948, 0x73 }, { 0x94c, 0xfc },
	{ 0x96c, 0x55 }, { 0x988, 0x78 }, { 0x994, 0x3b },
	{ 0x9b4, 0xf6 }, { 0x9c4, 0xff }, { 0x9c8, 0x20 },
	{ 0xa08, 0x2f }, { 0xb9c, 0x3f }, { 0x9cc, 0x00 },
	{ 0xcd8, 0xff }, { 0xcdc, 0x6e }, { 0x82c, 0x0f },
	{ 0x830, 0x60 }, { 0x834, 0x7e }, { 0xc08, 0x00 },
	{ 0xc10, 0x09 }, { 0xc40, 0x04 }, { 0xc70, 0x00 },
	{ 0x9b4, 0x76 },
};

/* PMA, per lane, for the 38.4 MHz reference clock. Also for an unused lane. */
static const struct reg_sequence gs201_pcie_pma_lane_ref[] = {
	{ 0xbcc, 0x41 }, { 0xbd4, 0x41 }, { 0xbdc, 0x68 },
	{ 0xbe0, 0x00 }, { 0xbe4, 0xd0 },
};

/* Everything off; the same registers are cleared before the setup */
static const struct reg_sequence gs201_pcie_pma_power_down[] = {
	{ 0x404, 0xa8 }, { 0x408, 0x20 }, { 0x40c, 0x0a },
	{ 0x800, 0x0a }, { 0x804, 0xbf }, { 0xa40, 0x02 },
	{ 0xa44, 0x2a }, { 0xa48, 0xaa }, { 0xa4c, 0xa8 },
	{ 0xa50, 0x80 }, { 0x1000, 0x0a }, { 0x1004, 0xbf },
	{ 0x1240, 0x02 }, { 0x1244, 0x2a }, { 0x1248, 0xaa },
	{ 0x124c, 0xa8 }, { 0x1250, 0x80 },
};

struct gs201_pcie_phy {
	struct device *dev;
	void __iomem *pma;
	void __iomem *pcs;
	void __iomem *rst;
	struct regmap *pmu;
	u32 pmu_offset;
	struct clk_bulk_data *clks;
	int num_clks;
	struct regulator_bulk_data supplies[2];
};

static void gs201_pcie_phy_write(void __iomem *base,
				 const struct reg_sequence *seq, size_t num)
{
	for (; num; num--, seq++)
		writel(seq->def, base + seq->reg);
}

static void gs201_pcie_phy_rmw(void __iomem *reg, u32 clear, u32 set)
{
	writel((readl(reg) & ~clear) | set, reg);
}

static int gs201_pcie_phy_setup(struct gs201_pcie_phy *priv)
{
	void __iomem *pma = priv->pma, *pcs = priv->pcs;
	unsigned int i;
	u32 val;
	int ret;

	/* undo the power down */
	writel(GS201_PMA_INPUT_CLK_INIT, pma + GS201_PMA_INPUT_CLK);
	fsleep(1000);
	for (i = 0; i < ARRAY_SIZE(gs201_pcie_pma_power_down); i++)
		writel(0, pma + gs201_pcie_pma_power_down[i].reg);
	writel(0, pcs + GS201_PCS_RATE_CTRL);

	writel(GS201_PMA_INPUT_CLK_INIT, pma + GS201_PMA_INPUT_CLK);
	gs201_pcie_phy_rmw(pcs + GS201_PCS_CLK_CTRL, 0,
			   GS201_PCS_CLK_CTRL_GLITCH);

	writel(1, priv->rst + GS201_RST_INIT);
	writel(1, priv->rst + GS201_RST_PORT);
	writel(1, priv->rst + GS201_RST_CMN);
	writel(0, priv->rst + GS201_RST_INIT);
	writel(0, priv->rst + GS201_RST_PORT);
	writel(0, priv->rst + GS201_RST_CMN);
	udelay(10);
	writel(1, priv->rst + GS201_RST_INIT);
	udelay(10);

	/* one lane, the second one only gets the reference clock setup */
	gs201_pcie_phy_write(pma, gs201_pcie_pma_common,
			     ARRAY_SIZE(gs201_pcie_pma_common));
	gs201_pcie_phy_write(pma, gs201_pcie_pma_lane,
			     ARRAY_SIZE(gs201_pcie_pma_lane));
	for (i = 0; i < GS201_PMA_LANES; i++)
		gs201_pcie_phy_write(pma + i * GS201_PMA_LANE_STRIDE,
				     gs201_pcie_pma_lane_ref,
				     ARRAY_SIZE(gs201_pcie_pma_lane_ref));

	writel(0, pcs + GS201_PCS_BIFURCATION);
	writel(0x700d5, pcs + GS201_PCS_RC_POWER);
	writel(0x300ff, pcs + GS201_PCS_L2_POWER);
	writel(0x40, pcs + GS201_PCS_L2_DELAY);
	gs201_pcie_phy_rmw(pcs + GS201_PCS_CLK_CTRL, 0,
			   GS201_PCS_CLK_CTRL_L12_GATE);
	writel(0x100b0808, pcs + GS201_PCS_BIAS_DELAY);

	writel(1, priv->rst + GS201_RST_CMN);
	writel(1, priv->rst + GS201_RST_PORT);

	gs201_pcie_phy_rmw(pma + GS201_PMA_XO_CTRL, GS201_PMA_XO_CTRL_CLR,
			   GS201_PMA_XO_CTRL_SET);
	/*
	 * Always start the frequency calibration from the initial value. The
	 * result of an earlier run can make the CDR fail.
	 */
	writel(GS201_PMA_AFC_MODE_RESTART, pma + GS201_PMA_AFC_MODE);

	ret = readl_poll_timeout(pma + GS201_PMA_PLL_STATUS, val,
				 val & GS201_PMA_PLL_LOCKED, 10,
				 GS201_LOCK_TIMEOUT_US);
	if (ret) {
		dev_err(priv->dev, "PLL does not lock (0x%x)\n", val);
		return ret;
	}

	/* the link can still train after this one, as downstream only log it */
	if (readl_poll_timeout(pma + GS201_PMA_OC_STATUS, val,
			       (val & GS201_PMA_OC_DONE) == GS201_PMA_OC_DONE,
			       10, GS201_LOCK_TIMEOUT_US))
		dev_warn(priv->dev, "offset calibration not done (0x%x)\n", val);

	return 0;
}

static void gs201_pcie_phy_down(struct gs201_pcie_phy *priv)
{
	gs201_pcie_phy_write(priv->pma, gs201_pcie_pma_power_down,
			     ARRAY_SIZE(gs201_pcie_pma_power_down));
	gs201_pcie_phy_rmw(priv->pma + GS201_PMA_ENABLE, GS201_PMA_ENABLE_EN, 0);
	gs201_pcie_phy_rmw(priv->pcs + GS201_PCS_RATE_CTRL,
			   GS201_PCS_RATE_CTRL_EN, 0);
}

static int gs201_pcie_phy_isolate(struct gs201_pcie_phy *priv, bool isolate)
{
	return regmap_update_bits(priv->pmu, priv->pmu_offset,
				  EXYNOS4_PHY_ENABLE,
				  isolate ? 0 : EXYNOS4_PHY_ENABLE);
}

static int gs201_pcie_phy_power_on(struct phy *phy)
{
	struct gs201_pcie_phy *priv = phy_get_drvdata(phy);
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(priv->supplies), priv->supplies);
	if (ret)
		return ret;

	ret = gs201_pcie_phy_isolate(priv, false);
	if (ret)
		goto err_supplies;

	ret = clk_bulk_prepare_enable(priv->num_clks, priv->clks);
	if (ret)
		goto err_isolate;

	ret = gs201_pcie_phy_setup(priv);
	if (ret)
		goto err_down;

	return 0;

err_down:
	gs201_pcie_phy_down(priv);
	clk_bulk_disable_unprepare(priv->num_clks, priv->clks);
err_isolate:
	gs201_pcie_phy_isolate(priv, true);
err_supplies:
	regulator_bulk_disable(ARRAY_SIZE(priv->supplies), priv->supplies);
	return ret;
}

static int gs201_pcie_phy_power_off(struct phy *phy)
{
	struct gs201_pcie_phy *priv = phy_get_drvdata(phy);

	gs201_pcie_phy_down(priv);
	clk_bulk_disable_unprepare(priv->num_clks, priv->clks);
	gs201_pcie_phy_isolate(priv, true);
	regulator_bulk_disable(ARRAY_SIZE(priv->supplies), priv->supplies);

	return 0;
}

static const struct phy_ops gs201_pcie_phy_ops = {
	.power_on	= gs201_pcie_phy_power_on,
	.power_off	= gs201_pcie_phy_power_off,
	.owner		= THIS_MODULE,
};

static int gs201_pcie_phy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct phy_provider *provider;
	struct gs201_pcie_phy *priv;
	struct phy *phy;
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;

	priv->pma = devm_platform_ioremap_resource_byname(pdev, "pma");
	if (IS_ERR(priv->pma))
		return PTR_ERR(priv->pma);

	priv->pcs = devm_platform_ioremap_resource_byname(pdev, "pcs");
	if (IS_ERR(priv->pcs))
		return PTR_ERR(priv->pcs);

	priv->rst = devm_platform_ioremap_resource_byname(pdev, "reset");
	if (IS_ERR(priv->rst))
		return PTR_ERR(priv->rst);

	priv->pmu = exynos_get_pmu_regmap_by_phandle(dev->of_node,
						     "samsung,pmu-syscon");
	if (IS_ERR(priv->pmu))
		return dev_err_probe(dev, PTR_ERR(priv->pmu), "no PMU\n");

	ret = of_property_read_u32_index(dev->of_node, "samsung,pmu-syscon", 1,
					 &priv->pmu_offset);
	if (ret)
		return dev_err_probe(dev, ret, "no PMU offset\n");

	ret = devm_clk_bulk_get_all(dev, &priv->clks);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to get clocks\n");
	priv->num_clks = ret;

	priv->supplies[0].supply = "vdd085";
	priv->supplies[1].supply = "vdd18";
	ret = devm_regulator_bulk_get(dev, ARRAY_SIZE(priv->supplies),
				      priv->supplies);
	if (ret)
		return dev_err_probe(dev, ret, "failed to get supplies\n");

	phy = devm_phy_create(dev, NULL, &gs201_pcie_phy_ops);
	if (IS_ERR(phy))
		return dev_err_probe(dev, PTR_ERR(phy), "failed to create PHY\n");

	phy_set_drvdata(phy, priv);

	provider = devm_of_phy_provider_register(dev, of_phy_simple_xlate);
	return PTR_ERR_OR_ZERO(provider);
}

static const struct of_device_id gs201_pcie_phy_of_match[] = {
	{ .compatible = "google,gs201-pcie-phy" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs201_pcie_phy_of_match);

static struct platform_driver gs201_pcie_phy_driver = {
	.probe	= gs201_pcie_phy_probe,
	.driver	= {
		.name		= "gs201-pcie-phy",
		.of_match_table	= gs201_pcie_phy_of_match,
	},
};
module_platform_driver(gs201_pcie_phy_driver);

MODULE_DESCRIPTION("Google gs201 PCIe PHY driver");
MODULE_LICENSE("GPL");
