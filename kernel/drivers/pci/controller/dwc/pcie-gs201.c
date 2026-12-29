// SPDX-License-Identifier: GPL-2.0-only
/*
 * PCIe host controller of the Google gs201 (Tensor G2) SoC
 *
 * A DesignWare controller with a Samsung sub controller ("ELBI") for the link
 * state machine, resets, interrupts and clock gating. The sequence is from the
 * downstream driver, there is no public documentation.
 */

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/pci-pwrctrl.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>

#include "pcie-designware.h"

/* ELBI */
#define GS201_IRQ(n)			(0x000 + (n) * 4)
#define GS201_IRQ_EN(n)			(0x010 + (n) * 4)
#define GS201_IRQ1_LINK_DOWN		BIT(10)
#define GS201_IRQ2_MSI			BIT(17)
#define GS201_IRQ2_CPL_TIMEOUT		BIT(24)
#define GS201_LTSSM_ENABLE		0x054
#define GS201_DEVICE_TYPE		0x080
#define GS201_DEVICE_TYPE_RC		0x4
#define GS201_LINK_STATE		0x2c8
#define GS201_LINK_STATE_LTSSM		GENMASK(5, 0)
#define GS201_LINK_DOWN_RST		0x3a0
#define GS201_LINK_DOWN_RST_MANUAL	BIT(1)
#define GS201_SOFT_RESET		0x3a4
#define GS201_SOFT_RESET_PWR		BIT(1)
#define GS201_SOFT_RESET_NON_STICKY	BIT(3)
#define GS201_QCH_SEL			0x3a8
#define GS201_QCH_SEL_GATING		GENMASK(11, 0)
#define GS201_L1_EXIT_MODE		0x3bc
#define GS201_L1_EXIT_MODE_APP_REQ	BIT(0)
#define GS201_L1_EXIT_MODE_NAK_MASTER	BIT(4)
#define GS201_MSTR_PEND_NAK		0x474
#define GS201_DBI_L1_EXIT_DISABLE	0x1078

/* DBI */
#define GS201_DBI_AUX_CLK_FREQ		0xb40
#define GS201_DBI_AUX_CLK_FREQ_MHZ	26
#define GS201_DBI_EQ_CTRL		0x890
#define GS201_DBI_EQ_CTRL_OFF		0x12000

struct gs201_pcie {
	struct dw_pcie pci;
	struct clk_bulk_data *clks;
	struct phy *phy;
	struct gpio_desc *perst;
	int irq;
};

#define to_gs201_pcie(p)	container_of(p, struct gs201_pcie, pci)

static u32 gs201_pcie_readl(struct gs201_pcie *gs, u32 reg)
{
	return readl(gs->pci.elbi_base + reg);
}

static void gs201_pcie_writel(struct gs201_pcie *gs, u32 val, u32 reg)
{
	writel(val, gs->pci.elbi_base + reg);
}

static void gs201_pcie_rmw(struct gs201_pcie *gs, u32 reg, u32 clear, u32 set)
{
	gs201_pcie_writel(gs, (gs201_pcie_readl(gs, reg) & ~clear) | set, reg);
}

static enum dw_pcie_ltssm gs201_pcie_get_ltssm(struct dw_pcie *pci)
{
	return FIELD_GET(GS201_LINK_STATE_LTSSM,
			 gs201_pcie_readl(to_gs201_pcie(pci), GS201_LINK_STATE));
}

static bool gs201_pcie_link_up(struct dw_pcie *pci)
{
	enum dw_pcie_ltssm state = gs201_pcie_get_ltssm(pci);

	return state >= DW_PCIE_LTSSM_RCVRY_LOCK &&
	       state <= DW_PCIE_LTSSM_L1_IDLE;
}

static int gs201_pcie_start_link(struct dw_pcie *pci)
{
	gs201_pcie_writel(to_gs201_pcie(pci), 1, GS201_LTSSM_ENABLE);
	return 0;
}

static void gs201_pcie_stop_link(struct dw_pcie *pci)
{
	gs201_pcie_writel(to_gs201_pcie(pci), 0, GS201_LTSSM_ENABLE);
}

static const struct dw_pcie_ops gs201_dw_pcie_ops = {
	.get_ltssm	= gs201_pcie_get_ltssm,
	.link_up	= gs201_pcie_link_up,
	.start_link	= gs201_pcie_start_link,
	.stop_link	= gs201_pcie_stop_link,
};

/*
 * The sub controller latches the edge of the MSI interrupt. Mask and unmask the
 * MSIs, to get a new edge for those that arrived while the others were handled.
 */
static void gs201_pcie_msi_retrigger(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	unsigned int ctrl, off;
	unsigned long flags;

	raw_spin_lock_irqsave(&pp->lock, flags);
	for (ctrl = 0; ctrl < pp->num_vectors / MAX_MSI_IRQS_PER_CTRL; ctrl++) {
		off = ctrl * MSI_REG_CTRL_BLOCK_SIZE;
		dw_pcie_writel_dbi(pci, PCIE_MSI_INTR0_MASK + off, ~0);
		dw_pcie_writel_dbi(pci, PCIE_MSI_INTR0_MASK + off,
				   pp->irq_mask[ctrl]);
	}
	raw_spin_unlock_irqrestore(&pp->lock, flags);
}

static irqreturn_t gs201_pcie_irq(int irq, void *arg)
{
	struct gs201_pcie *gs = arg;
	struct dw_pcie_rp *pp = &gs->pci.pp;
	u32 stat[3], handled = 0;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(stat); i++) {
		stat[i] = gs201_pcie_readl(gs, GS201_IRQ(i));
		gs201_pcie_writel(gs, stat[i], GS201_IRQ(i));
		handled |= stat[i];
	}

	if (stat[1] & GS201_IRQ1_LINK_DOWN)
		dev_err_ratelimited(gs->pci.dev, "link down\n");

	if (stat[2] & GS201_IRQ2_CPL_TIMEOUT)
		dev_err_ratelimited(gs->pci.dev, "completion timeout\n");

	if (stat[2] & GS201_IRQ2_MSI) {
		dw_handle_msi_irq(pp);
		gs201_pcie_msi_retrigger(pp);
	}

	return handled ? IRQ_HANDLED : IRQ_NONE;
}

static void gs201_pcie_irq_disable(struct gs201_pcie *gs)
{
	unsigned int i;

	for (i = 0; i < 3; i++)
		gs201_pcie_writel(gs, 0, GS201_IRQ_EN(i));
}

static void gs201_pcie_irq_enable(struct gs201_pcie *gs)
{
	unsigned int i;

	for (i = 0; i < 3; i++)
		gs201_pcie_writel(gs, gs201_pcie_readl(gs, GS201_IRQ(i)),
				  GS201_IRQ(i));

	gs201_pcie_writel(gs, GS201_IRQ1_LINK_DOWN, GS201_IRQ_EN(1));
	gs201_pcie_writel(gs, GS201_IRQ2_MSI | GS201_IRQ2_CPL_TIMEOUT,
			  GS201_IRQ_EN(2));
}

static void gs201_pcie_core_reset(struct gs201_pcie *gs)
{
	gs201_pcie_rmw(gs, GS201_SOFT_RESET, GS201_SOFT_RESET_PWR, 0);
	fsleep(1000);
	gs201_pcie_rmw(gs, GS201_SOFT_RESET, 0, GS201_SOFT_RESET_PWR);

	gs201_pcie_writel(gs, GS201_DEVICE_TYPE_RC, GS201_DEVICE_TYPE);

	gs201_pcie_rmw(gs, GS201_SOFT_RESET, 0, GS201_SOFT_RESET_NON_STICKY);
	fsleep(10);
	gs201_pcie_rmw(gs, GS201_SOFT_RESET, GS201_SOFT_RESET_NON_STICKY, 0);
	fsleep(1000);
	gs201_pcie_rmw(gs, GS201_SOFT_RESET, 0, GS201_SOFT_RESET_NON_STICKY);
}

/*
 * L1 needs more work here: the PHY has to restore its clock recovery when it
 * leaves L1.2. Don't offer ASPM until that is done.
 */
static void gs201_pcie_hide_aspm(struct dw_pcie *pci)
{
	u8 cap = dw_pcie_find_capability(pci, PCI_CAP_ID_EXP);
	u32 val;

	dw_pcie_dbi_ro_wr_en(pci);
	val = dw_pcie_readl_dbi(pci, cap + PCI_EXP_LNKCAP);
	val &= ~PCI_EXP_LNKCAP_ASPMS;
	dw_pcie_writel_dbi(pci, cap + PCI_EXP_LNKCAP, val);
	dw_pcie_dbi_ro_wr_dis(pci);
}

static int gs201_pcie_host_init(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	struct gs201_pcie *gs = to_gs201_pcie(pci);
	int ret;

	ret = phy_init(gs->phy);
	if (ret)
		return ret;

	/*
	 * No access to the ELBI and DBI registers before this: they do not
	 * answer while the PHY is isolated, and the CPU hangs.
	 */
	ret = phy_power_on(gs->phy);
	if (ret)
		goto err_phy_exit;

	gs201_pcie_irq_disable(gs);
	gs201_pcie_core_reset(gs);
	dw_pcie_writel_dbi(pci, GS201_DBI_EQ_CTRL, GS201_DBI_EQ_CTRL_OFF);

	ret = pci_pwrctrl_power_on_devices(pci->dev);
	if (ret)
		goto err_phy_off;

	/* downstream waits 18 to 22 ms between PERST# and the link training */
	gpiod_set_value_cansleep(gs->perst, 0);
	fsleep(20000);

	gs201_pcie_rmw(gs, GS201_L1_EXIT_MODE, 0,
		       GS201_L1_EXIT_MODE_APP_REQ |
		       GS201_L1_EXIT_MODE_NAK_MASTER);
	gs201_pcie_writel(gs, GS201_LINK_DOWN_RST_MANUAL, GS201_LINK_DOWN_RST);
	gs201_pcie_rmw(gs, GS201_QCH_SEL, GS201_QCH_SEL_GATING, 0);
	gs201_pcie_writel(gs, 1, GS201_MSTR_PEND_NAK);
	gs201_pcie_writel(gs, 1, GS201_DBI_L1_EXIT_DISABLE);

	dw_pcie_writel_dbi(pci, GS201_DBI_AUX_CLK_FREQ,
			   GS201_DBI_AUX_CLK_FREQ_MHZ);
	gs201_pcie_hide_aspm(pci);

	gs201_pcie_irq_enable(gs);
	enable_irq(gs->irq);

	return 0;

err_phy_off:
	phy_power_off(gs->phy);
err_phy_exit:
	phy_exit(gs->phy);
	return ret;
}

static void gs201_pcie_host_deinit(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	struct gs201_pcie *gs = to_gs201_pcie(pci);

	disable_irq(gs->irq);
	gs201_pcie_irq_disable(gs);
	gpiod_set_value_cansleep(gs->perst, 1);
	pci_pwrctrl_power_off_devices(pci->dev);

	gs201_pcie_rmw(gs, GS201_SOFT_RESET, GS201_SOFT_RESET_PWR, 0);
	udelay(20);
	gs201_pcie_rmw(gs, GS201_SOFT_RESET, 0, GS201_SOFT_RESET_PWR);

	phy_power_off(gs->phy);
	phy_exit(gs->phy);
}

static const struct dw_pcie_host_ops gs201_pcie_host_ops = {
	.init	= gs201_pcie_host_init,
	.deinit	= gs201_pcie_host_deinit,
};

static int gs201_pcie_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gs201_pcie *gs;
	struct dw_pcie_rp *pp;
	int ret;

	gs = devm_kzalloc(dev, sizeof(*gs), GFP_KERNEL);
	if (!gs)
		return -ENOMEM;

	gs->pci.dev = dev;
	gs->pci.ops = &gs201_dw_pcie_ops;
	pp = &gs->pci.pp;
	pp->ops = &gs201_pcie_host_ops;
	/* no line of its own, gs201_pcie_irq() handles the MSIs */
	pp->msi_irq[0] = -ENODEV;
	platform_set_drvdata(pdev, gs);

	gs->perst = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(gs->perst))
		return dev_err_probe(dev, PTR_ERR(gs->perst), "no PERST#\n");

	gs->phy = devm_phy_get(dev, NULL);
	if (IS_ERR(gs->phy))
		return dev_err_probe(dev, PTR_ERR(gs->phy), "no PHY\n");

	ret = devm_clk_bulk_get_all_enabled(dev, &gs->clks);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to enable clocks\n");

	gs->irq = platform_get_irq(pdev, 0);
	if (gs->irq < 0)
		return gs->irq;

	/* enabled once the registers can be accessed */
	ret = devm_request_irq(dev, gs->irq, gs201_pcie_irq,
			       IRQF_NO_THREAD | IRQF_NO_AUTOEN, dev_name(dev),
			       gs);
	if (ret)
		return ret;

	ret = pci_pwrctrl_create_devices(dev);
	if (ret)
		return ret;

	ret = dw_pcie_host_init(pp);
	if (ret) {
		if (ret != -EPROBE_DEFER)
			pci_pwrctrl_destroy_devices(dev);
		return dev_err_probe(dev, ret, "failed to start the host\n");
	}

	return 0;
}

static void gs201_pcie_remove(struct platform_device *pdev)
{
	struct gs201_pcie *gs = platform_get_drvdata(pdev);

	dw_pcie_host_deinit(&gs->pci.pp);
	pci_pwrctrl_destroy_devices(&pdev->dev);
}

static const struct of_device_id gs201_pcie_of_match[] = {
	{ .compatible = "google,gs201-pcie" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs201_pcie_of_match);

static struct platform_driver gs201_pcie_driver = {
	.probe	= gs201_pcie_probe,
	.remove	= gs201_pcie_remove,
	.driver	= {
		.name			= "gs201-pcie",
		.of_match_table		= gs201_pcie_of_match,
		.suppress_bind_attrs	= true,
	},
};
module_platform_driver(gs201_pcie_driver);

MODULE_DESCRIPTION("Google gs201 PCIe host controller driver");
MODULE_LICENSE("GPL");
