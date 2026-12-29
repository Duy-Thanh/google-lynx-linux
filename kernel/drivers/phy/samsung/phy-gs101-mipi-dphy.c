// SPDX-License-Identifier: GPL-2.0-only
/*
 * MIPI D-PHY of the DSI hosts on Google gs101/gs201 (Tensor)
 *
 * One master clock lane, four master data lanes and the PLL that makes the high
 * speed clock. The bootloader can hand the PHY over running; it is then left
 * alone until it is powered off for the first time.
 */

#include <linux/bitfield.h>
#include <linux/clk.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/math64.h>
#include <linux/mfd/syscon.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/phy/phy.h>
#include <linux/phy/phy-mipi-dphy.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/units.h>

/* "bias" registers */
#define BIAS_CON(n)			(0x0000 + 4 * (n))

/* "phy" registers */
#define PLL_CON0			0x0000
#define PLL_CON0_EN			BIT(12)
#define PLL_CON0_S			GENMASK(10, 8)
#define PLL_CON0_P			GENMASK(5, 0)
#define PLL_CON1			0x0004
#define PLL_CON1_K			GENMASK(15, 0)
#define PLL_CON2			0x0008
#define PLL_CON2_M			GENMASK(9, 0)
#define PLL_CON3			0x000c
#define PLL_CON4			0x0010
#define PLL_CON5			0x0014
#define PLL_CON6			0x0018
#define PLL_CON6_WCLK_BUF_SFT_CNT	GENMASK(11, 8)
#define PLL_CON7			0x001c	/* lock time, in reference clocks */
#define PLL_CON8			0x0020	/* stable time */
#define PLL_STAT0			0x0040
#define PLL_STAT0_LOCK			BIT(0)

#define MC_BASE				0x0200	/* clock lane */
#define MD_BASE(n)			(0x0300 + 0x100 * (n))	/* data lane n */
#define LANE_GNR_CON0			0x0000
#define GNR_CON0_PHY_READY		BIT(1)
#define GNR_CON0_PHY_ENABLE		BIT(0)
#define LANE_GNR_CON1			0x0004	/* time until PHY_READY */
#define LANE_ANA_CON(n)			(0x0008 + 4 * (n))
#define LANE_TIME_CON0			0x0030
#define TIME_CON0_HSTX_CLK_SEL		BIT(12)
#define TIME_CON0_TLPX			GENMASK(11, 4)
#define LANE_TIME_CON1			0x0034
#define TIME_CON1_ZERO			GENMASK(15, 8)
#define TIME_CON1_PREPARE		GENMASK(7, 0)
#define LANE_TIME_CON2			0x0038
#define TIME_CON2_THS_EXIT		GENMASK(15, 8)
#define TIME_CON2_TRAIL			GENMASK(7, 0)
#define LANE_TIME_CON3			0x003c
#define TIME_CON3_TCLK_POST		GENMASK(7, 0)	/* clock lane */
#define TIME_CON3_TTA_GET		GENMASK(7, 4)	/* data lanes */
#define LANE_TIME_CON4			0x0040
#define TIME_CON4_ULPS_EXIT		GENMASK(9, 0)
#define MC_DESKEW_CON0			0x0250

/* DISP system registers */
#define SYSREG_MIPI_PHY_CON		0x1008
#define MIPI_PHY_CON_SEL_RESETN		BIT(4)	/* 0: reset from this register */
#define MIPI_PHY_CON_M_RESETN		BIT(0)

#define GS101_DPHY_LANES		4
#define GS101_DPHY_PLL_P		2
#define GS101_DPHY_PLL_S		2
#define GS101_DPHY_TIMEOUT_US		2000

struct gs101_dphy_timing {
	u16 mbps;
	u8 clk_prepare;
	u8 clk_zero;
	u8 clk_post;
	u8 clk_trail;
	u8 hs_prepare;
	u8 hs_zero;
	u8 hs_trail;
	u8 lpx;
	u8 hs_exit;
};

/*
 * In units of the PHY, from the vendor. The entry is the first one that is not
 * slower than the link. Only the rates that fit the fixed PLL dividers.
 */
static const struct gs101_dphy_timing gs101_dphy_timings[] = {
	{ 1000, 39, 16, 3, 60, 40, 6, 53, 29, 5 },
	{ 1010, 40, 16, 4, 60, 40, 6, 53, 30, 6 },
	{ 1020, 40, 16, 4, 61, 41, 6, 54, 30, 6 },
	{ 1030, 41, 16, 4, 61, 41, 6, 54, 30, 6 },
	{ 1040, 41, 16, 4, 61, 41, 6, 54, 31, 6 },
	{ 1050, 41, 17, 4, 62, 42, 6, 55, 31, 6 },
	{ 1060, 42, 17, 4, 62, 42, 6, 55, 31, 6 },
	{ 1070, 42, 17, 4, 62, 43, 6, 56, 32, 6 },
	{ 1080, 43, 17, 4, 63, 43, 6, 56, 32, 6 },
	{ 1090, 43, 17, 4, 63, 43, 6, 56, 32, 6 },
	{ 1100, 43, 17, 4, 63, 44, 6, 57, 32, 6 },
	{ 1110, 44, 18, 4, 64, 44, 7, 57, 33, 6 },
	{ 1120, 44, 18, 4, 64, 44, 7, 57, 33, 6 },
	{ 1130, 45, 18, 4, 64, 45, 7, 58, 33, 6 },
	{ 1140, 45, 18, 4, 65, 45, 7, 58, 34, 6 },
	{ 1150, 45, 18, 4, 65, 46, 7, 58, 34, 7 },
	{ 1160, 46, 18, 4, 65, 46, 7, 59, 34, 7 },
	{ 1170, 46, 19, 4, 66, 46, 7, 59, 35, 7 },
	{ 1180, 47, 19, 4, 66, 47, 7, 59, 35, 7 },
	{ 1190, 47, 19, 4, 66, 47, 7, 60, 35, 7 },
	{ 1200, 47, 19, 4, 67, 48, 7, 60, 35, 7 },
};

struct gs101_dphy {
	struct device *dev;
	void __iomem *bias;
	void __iomem *regs;
	struct regmap *sysreg;
	struct clk *ref;
	struct phy_configure_opts_mipi_dphy cfg;
};

static const struct gs101_dphy_timing *gs101_dphy_find_timing(unsigned long rate)
{
	int i;

	if (rate < gs101_dphy_timings[0].mbps * HZ_PER_MHZ)
		return NULL;

	for (i = 0; i < ARRAY_SIZE(gs101_dphy_timings); i++)
		if (gs101_dphy_timings[i].mbps * HZ_PER_MHZ >= rate)
			return &gs101_dphy_timings[i];

	return NULL;
}

static void gs101_dphy_set_pll(struct gs101_dphy *dphy)
{
	unsigned long ref = clk_get_rate(dphy->ref);
	u32 mk, m;

	/* bit rate = 2 * ref * (M + K / 65536) / (P * 2^S), K is signed */
	mk = DIV_ROUND_CLOSEST_ULL((u64)dphy->cfg.hs_clk_rate *
				   (GS101_DPHY_PLL_P << GS101_DPHY_PLL_S) << 15, ref);
	m = (mk + BIT(15)) >> 16;

	writel(FIELD_PREP(PLL_CON0_S, GS101_DPHY_PLL_S) |
	       FIELD_PREP(PLL_CON0_P, GS101_DPHY_PLL_P), dphy->regs + PLL_CON0);
	writel(FIELD_PREP(PLL_CON1_K, mk & 0xffff), dphy->regs + PLL_CON1);
	writel(FIELD_PREP(PLL_CON2_M, m), dphy->regs + PLL_CON2);
	writel(0, dphy->regs + PLL_CON3);
	writel(0, dphy->regs + PLL_CON4);
	writel(0x500, dphy->regs + PLL_CON5);
	writel(FIELD_PREP(PLL_CON6_WCLK_BUF_SFT_CNT, 3) | 0x8e, dphy->regs + PLL_CON6);
	writel(500 * GS101_DPHY_PLL_P, dphy->regs + PLL_CON7);
	writel(0xa28, dphy->regs + PLL_CON8);
}

static void gs101_dphy_set_lane(struct gs101_dphy *dphy, u32 lane, int num_ana)
{
	int i;

	writel(0, dphy->regs + lane + LANE_GNR_CON0);
	writel(0x1450, dphy->regs + lane + LANE_GNR_CON1);
	writel(0x7033, dphy->regs + lane + LANE_ANA_CON(0));
	for (i = 1; i < num_ana; i++)
		writel(0, dphy->regs + lane + LANE_ANA_CON(i));
}

static void gs101_dphy_set_timing(struct gs101_dphy *dphy,
				  const struct gs101_dphy_timing *t)
{
	/* below 1.5 Gb/s the lanes use the bit clock and need no deskew */
	u32 lpx = TIME_CON0_HSTX_CLK_SEL | FIELD_PREP(TIME_CON0_TLPX, t->lpx);
	/* 25 us in escape clocks */
	u32 ulps = FIELD_PREP(TIME_CON4_ULPS_EXIT,
			      dphy->cfg.lp_clk_rate / HZ_PER_MHZ * 25);
	void __iomem *lane = dphy->regs + MC_BASE;
	int i;

	writel(ulps, lane + LANE_TIME_CON4);
	writel(lpx, lane + LANE_TIME_CON0);
	writel(0, dphy->regs + MC_DESKEW_CON0);
	writel(FIELD_PREP(TIME_CON1_PREPARE, t->clk_prepare) |
	       FIELD_PREP(TIME_CON1_ZERO, t->clk_zero), lane + LANE_TIME_CON1);
	writel(FIELD_PREP(TIME_CON2_THS_EXIT, t->hs_exit) |
	       FIELD_PREP(TIME_CON2_TRAIL, t->clk_trail), lane + LANE_TIME_CON2);
	writel(FIELD_PREP(TIME_CON3_TCLK_POST, t->clk_post), lane + LANE_TIME_CON3);

	for (i = 0; i < GS101_DPHY_LANES; i++) {
		lane = dphy->regs + MD_BASE(i);

		writel(ulps, lane + LANE_TIME_CON4);
		writel(lpx, lane + LANE_TIME_CON0);
		writel(FIELD_PREP(TIME_CON1_PREPARE, t->hs_prepare) |
		       FIELD_PREP(TIME_CON1_ZERO, t->hs_zero), lane + LANE_TIME_CON1);
		writel(FIELD_PREP(TIME_CON2_THS_EXIT, t->hs_exit) |
		       FIELD_PREP(TIME_CON2_TRAIL, t->hs_trail), lane + LANE_TIME_CON2);
		writel(FIELD_PREP(TIME_CON3_TTA_GET, 3), lane + LANE_TIME_CON3);
	}
}

static int gs101_dphy_wait_pll(struct gs101_dphy *dphy, u32 lock)
{
	u32 val;

	return readl_poll_timeout(dphy->regs + PLL_STAT0, val,
				  (val & PLL_STAT0_LOCK) == lock,
				  10, GS101_DPHY_TIMEOUT_US);
}

static int gs101_dphy_enable_lanes(struct gs101_dphy *dphy, bool on)
{
	u32 val, ready = on ? GNR_CON0_PHY_READY : 0;
	int i, ret;

	/* the clock lane, then the data lanes; the registers are 0x100 apart */
	for (i = 0; i <= dphy->cfg.lanes; i++)
		writel(on ? GNR_CON0_PHY_ENABLE : 0,
		       dphy->regs + MC_BASE + 0x100 * i + LANE_GNR_CON0);

	for (i = 0; i <= dphy->cfg.lanes; i++) {
		ret = readl_poll_timeout(dphy->regs + MC_BASE + 0x100 * i + LANE_GNR_CON0,
					 val, (val & GNR_CON0_PHY_READY) == ready,
					 10, GS101_DPHY_TIMEOUT_US);
		if (ret) {
			dev_err(dphy->dev, "lane %d not %s\n", i, on ? "ready" : "off");
			return ret;
		}
	}

	return 0;
}

static int gs101_dphy_power_off(struct phy *phy)
{
	struct gs101_dphy *dphy = phy_get_drvdata(phy);
	int ret, err;

	regmap_clear_bits(dphy->sysreg, SYSREG_MIPI_PHY_CON, MIPI_PHY_CON_M_RESETN);

	ret = gs101_dphy_enable_lanes(dphy, false);

	writel(readl(dphy->regs + PLL_CON0) & ~PLL_CON0_EN, dphy->regs + PLL_CON0);
	err = gs101_dphy_wait_pll(dphy, 0);
	if (err)
		dev_err(dphy->dev, "PLL not off\n");

	return ret ?: err;
}

static int gs101_dphy_power_on(struct phy *phy)
{
	static const u32 bias[] = { 0x10, 0x110, 0x3223, 0, 0 };
	struct gs101_dphy *dphy = phy_get_drvdata(phy);
	const struct gs101_dphy_timing *timing;
	int i, ret;

	timing = gs101_dphy_find_timing(dphy->cfg.hs_clk_rate);
	if (!timing)
		return -EINVAL;

	/* running since the bootloader */
	if (readl(dphy->regs + PLL_STAT0) & PLL_STAT0_LOCK)
		return 0;

	regmap_clear_bits(dphy->sysreg, SYSREG_MIPI_PHY_CON,
			  MIPI_PHY_CON_SEL_RESETN | MIPI_PHY_CON_M_RESETN);

	for (i = 0; i < ARRAY_SIZE(bias); i++)
		writel(bias[i], dphy->bias + BIAS_CON(i));

	gs101_dphy_set_pll(dphy);
	gs101_dphy_set_timing(dphy, timing);
	gs101_dphy_set_lane(dphy, MC_BASE, 2);
	for (i = 0; i < GS101_DPHY_LANES; i++)
		gs101_dphy_set_lane(dphy, MD_BASE(i), 4);

	writel(readl(dphy->regs + PLL_CON0) | PLL_CON0_EN, dphy->regs + PLL_CON0);
	ret = gs101_dphy_wait_pll(dphy, PLL_STAT0_LOCK);
	if (ret) {
		dev_err(dphy->dev, "PLL does not lock\n");
		goto err_off;
	}

	ret = gs101_dphy_enable_lanes(dphy, true);
	if (ret)
		goto err_off;

	regmap_set_bits(dphy->sysreg, SYSREG_MIPI_PHY_CON, MIPI_PHY_CON_M_RESETN);

	return 0;

err_off:
	gs101_dphy_power_off(phy);
	return ret;
}

static int gs101_dphy_validate(struct phy *phy, enum phy_mode mode, int submode,
			       union phy_configure_opts *opts)
{
	if (mode != PHY_MODE_MIPI_DPHY)
		return -EINVAL;

	if (opts->mipi_dphy.lanes < 1 || opts->mipi_dphy.lanes > GS101_DPHY_LANES ||
	    !gs101_dphy_find_timing(opts->mipi_dphy.hs_clk_rate))
		return -EINVAL;

	return 0;
}

/* takes effect at the next power on */
static int gs101_dphy_configure(struct phy *phy, union phy_configure_opts *opts)
{
	struct gs101_dphy *dphy = phy_get_drvdata(phy);
	int ret;

	ret = gs101_dphy_validate(phy, PHY_MODE_MIPI_DPHY, 0, opts);
	if (ret)
		return ret;

	dphy->cfg = opts->mipi_dphy;

	return 0;
}

static const struct phy_ops gs101_dphy_ops = {
	.power_on = gs101_dphy_power_on,
	.power_off = gs101_dphy_power_off,
	.configure = gs101_dphy_configure,
	.validate = gs101_dphy_validate,
	.owner = THIS_MODULE,
};

static int gs101_dphy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct phy_provider *provider;
	struct gs101_dphy *dphy;
	struct phy *phy;
	int ret;

	dphy = devm_kzalloc(dev, sizeof(*dphy), GFP_KERNEL);
	if (!dphy)
		return -ENOMEM;

	dphy->dev = dev;

	dphy->regs = devm_platform_ioremap_resource_byname(pdev, "phy");
	if (IS_ERR(dphy->regs))
		return PTR_ERR(dphy->regs);

	dphy->bias = devm_platform_ioremap_resource_byname(pdev, "bias");
	if (IS_ERR(dphy->bias))
		return PTR_ERR(dphy->bias);

	dphy->ref = devm_clk_get_enabled(dev, "ref");
	if (IS_ERR(dphy->ref))
		return dev_err_probe(dev, PTR_ERR(dphy->ref),
				     "failed to get the reference clock\n");

	dphy->sysreg = syscon_regmap_lookup_by_phandle(dev->of_node, "samsung,sysreg");
	if (IS_ERR(dphy->sysreg))
		return dev_err_probe(dev, PTR_ERR(dphy->sysreg),
				     "failed to get the system registers\n");

	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return ret;

	phy = devm_phy_create(dev, NULL, &gs101_dphy_ops);
	if (IS_ERR(phy))
		return dev_err_probe(dev, PTR_ERR(phy), "failed to create the PHY\n");

	phy_set_drvdata(phy, dphy);

	provider = devm_of_phy_provider_register(dev, of_phy_simple_xlate);

	return PTR_ERR_OR_ZERO(provider);
}

static const struct of_device_id gs101_dphy_of_match[] = {
	{ .compatible = "google,gs201-mipi-dphy" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs101_dphy_of_match);

static struct platform_driver gs101_dphy_driver = {
	.probe = gs101_dphy_probe,
	.driver = {
		.name = "gs101-mipi-dphy",
		.of_match_table = gs101_dphy_of_match,
	},
};
module_platform_driver(gs101_dphy_driver);

MODULE_AUTHOR("Nekkochan <nekkochan0x0007@proton.me>");
MODULE_DESCRIPTION("Google gs101/gs201 MIPI D-PHY driver");
MODULE_LICENSE("GPL");
