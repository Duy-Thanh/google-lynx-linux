// SPDX-License-Identifier: GPL-2.0-only
/*
 * Google gs101/gs201 MIPI DSI host (DSIM)
 *
 * Command mode with a compressed (DSC) stream only. The bootloader hands the link
 * over running. It is kept until the output is turned off for the first time and
 * set up here from then on. Commands go out over the running link; the hardware
 * arbitrates between them and the frames.
 */

#include <linux/bitfield.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/phy/phy.h>
#include <linux/phy/phy-mipi-dphy.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/unaligned.h>
#include <linux/units.h>

#include <video/mipi_display.h>

#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_atomic.h>
#include <drm/drm_atomic_state_helper.h>
#include <drm/drm_bridge.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_print.h>

#include "exynos_drm_drv.h"
#include "gs101_drm_decon.h"

#define DSIM_SWRST			0x0004
#define SWRST_RESET			BIT(0)
#define DSIM_LINK_STATUS3		0x0014
#define LINK_STATUS3_PLL_STABLE		BIT(0)
#define DSIM_DPHY_STATUS		0x001c
#define DPHY_STATUS_STOPSTATE_CLK	BIT(8)
#define DSIM_CLK_CTRL			0x0020
#define CLK_CTRL_CLOCK_SEL		BIT(26)	/* 0: oscillator, 1: word clock */
#define CLK_CTRL_NONCONT_CLOCK_LANE	BIT(25)
#define CLK_CTRL_TX_REQUEST_HSCLK	BIT(20)
#define CLK_CTRL_WORDCLK_EN		BIT(17)
#define CLK_CTRL_ESCCLK_EN		BIT(16)
#define CLK_CTRL_LANE_ESCCLK_EN		GENMASK(12, 8)
#define CLK_CTRL_ESC_PRESCALER		GENMASK(7, 0)
#define DSIM_DESKEW_CTRL		0x0024
#define DESKEW_CTRL_HW_EN		BIT(15)
#define DSIM_TIMEOUT			0x0028
#define TIMEOUT_BTA			GENMASK(31, 16)
#define TIMEOUT_LPRX			GENMASK(15, 0)
#define DSIM_ESCMODE			0x002c
#define ESCMODE_STOP_STATE_CNT		GENMASK(31, 21)
#define DSIM_NUM_OF_TRANSFER		0x0030
#define DSIM_UNDERRUN_CTRL		0x0034
#define DSIM_THRESHOLD			0x0038
#define DSIM_RESOL			0x003c
#define RESOL_VRESOL			GENMASK(28, 16)
#define RESOL_HRESOL			GENMASK(12, 0)
#define DSIM_CONFIG			0x004c
#define CONFIG_CPRS_EN			BIT(19)
#define CONFIG_PIXEL_FORMAT		GENMASK(14, 9)
#define CONFIG_PIXEL_FORMAT_RGB24	0x3e
#define CONFIG_EOTP_EN			BIT(7)
#define CONFIG_NUM_OF_DATA_LANE		GENMASK(6, 5)
#define CONFIG_LANES_EN			GENMASK(4, 0)
#define DSIM_INTSRC			0x0050
#define INTSRC_PL_FIFO_EMPTY		BIT(29)
#define INTSRC_PH_FIFO_EMPTY		BIT(28)
#define INTSRC_LPRX_TOUT		BIT(21)
#define INTSRC_BTA_TOUT			BIT(20)
#define INTSRC_RX_DATA_DONE		BIT(18)
#define INTSRC_RX_ACK			BIT(16)
#define INTSRC_RX_ECC			BIT(15)
#define INTSRC_RX_CRC			BIT(14)
#define INTSRC_CMD			(INTSRC_PL_FIFO_EMPTY | INTSRC_PH_FIFO_EMPTY | \
					 INTSRC_LPRX_TOUT | INTSRC_BTA_TOUT | \
					 INTSRC_RX_DATA_DONE | INTSRC_RX_ACK | \
					 INTSRC_RX_ECC | INTSRC_RX_CRC)
#define DSIM_INTMSK			0x0054
#define DSIM_PKTHDR			0x0058
#define PKTHDR_BTA			BIT(24)
#define DSIM_PAYLOAD			0x005c
#define DSIM_RXFIFO			0x0060
#define RXFIFO_TYPE			GENMASK(7, 0)
#define RXFIFO_DATA0			GENMASK(15, 8)
#define RXFIFO_DATA1			GENMASK(23, 16)
#define RXFIFO_LEN			GENMASK(23, 8)
#define DSIM_SFR_CTRL			0x0064
#define SFR_CTRL_SHADOW_REG_READ_EN	BIT(1)
#define SFR_CTRL_SHADOW_EN		BIT(0)
#define DSIM_FIFOCTRL			0x0068
#define FIFOCTRL_EMPTY_RX		BIT(12)
#define DSIM_CPRS_CTRL			0x0074
#define CPRS_CTRL_MULTI_SLICE_PACKET	BIT(3)
#define CPRS_CTRL_NUM_OF_SLICE		GENMASK(2, 0)
#define DSIM_SLICE01			0x0078
#define SLICE01_SLICE1			GENMASK(28, 16)
#define SLICE01_SLICE0			GENMASK(12, 0)
#define DSIM_CMD_CONFIG			0x0080
#define CMD_CONFIG_PKT_GO_EN		BIT(16)
#define DSIM_CMD_TE_CTRL0		0x0084
#define DSIM_CMD_TE_CTRL1		0x0088
#define CMD_TE_CTRL1_PROTECT_ON		GENMASK(31, 16)
#define CMD_TE_CTRL1_TOUT		GENMASK(15, 0)

#define DSIM_TX_FIFO_SIZE		2048
#define DSIM_RX_FIFO_SIZE		256
/* a command waits for the frame in flight */
#define DSIM_TX_TIMEOUT_US		50000
#define DSIM_RX_TIMEOUT_US		100000
#define DSIM_LINK_TIMEOUT_US		2000

#define DSIM_MAX_ESC_CLK_MHZ		20

struct gs101_dsim {
	struct device *dev;
	void __iomem *regs;
	struct drm_bridge bridge;
	struct mipi_dsi_host host;
	struct mipi_dsi_device *device;
	struct phy *phy;
	struct phy_configure_opts_mipi_dphy phy_cfg;
	u32 esc_div;
	struct mutex lock;	/* one command at a time, and the state of the link */
	bool link_on;		/* holds a runtime PM reference */
};

static struct gs101_dsim *host_to_dsim(struct mipi_dsi_host *host)
{
	return container_of(host, struct gs101_dsim, host);
}

static void gs101_dsim_write_payload(struct gs101_dsim *dsim, const u8 *buf, size_t len)
{
	for (; len >= 4; buf += 4, len -= 4)
		writel(get_unaligned_le32(buf), dsim->regs + DSIM_PAYLOAD);

	if (len) {
		u32 val = 0;

		memcpy(&val, buf, len);
		writel(le32_to_cpu((__force __le32)val), dsim->regs + DSIM_PAYLOAD);
	}
}

static void gs101_dsim_drain_rx(struct gs101_dsim *dsim)
{
	int i;

	for (i = 0; i < DSIM_RX_FIFO_SIZE / 4; i++) {
		if (readl(dsim->regs + DSIM_FIFOCTRL) & FIFOCTRL_EMPTY_RX)
			break;
		readl(dsim->regs + DSIM_RXFIFO);
	}
}

static int gs101_dsim_wait_int(struct gs101_dsim *dsim, u32 mask, u32 timeout_us)
{
	u32 val;

	return readl_poll_timeout(dsim->regs + DSIM_INTSRC, val,
				  (val & mask) == mask, 50, timeout_us);
}

static ssize_t gs101_dsim_read_response(struct gs101_dsim *dsim,
					const struct mipi_dsi_msg *msg)
{
	u8 *buf = msg->rx_buf;
	size_t len, i;
	u32 val;
	int ret;

	ret = gs101_dsim_wait_int(dsim, INTSRC_RX_DATA_DONE, DSIM_RX_TIMEOUT_US);
	if (ret)
		return ret;

	val = readl(dsim->regs + DSIM_RXFIFO);
	switch (FIELD_GET(RXFIFO_TYPE, val)) {
	case MIPI_DSI_RX_DCS_SHORT_READ_RESPONSE_1BYTE:
	case MIPI_DSI_RX_GENERIC_SHORT_READ_RESPONSE_1BYTE:
		len = min(msg->rx_len, 1);
		break;
	case MIPI_DSI_RX_DCS_SHORT_READ_RESPONSE_2BYTE:
	case MIPI_DSI_RX_GENERIC_SHORT_READ_RESPONSE_2BYTE:
		len = min(msg->rx_len, 2);
		break;
	case MIPI_DSI_RX_DCS_LONG_READ_RESPONSE:
	case MIPI_DSI_RX_GENERIC_LONG_READ_RESPONSE:
		len = min(msg->rx_len, FIELD_GET(RXFIFO_LEN, val));
		for (i = 0; i < len; i++, val >>= 8) {
			if (!(i % 4))
				val = readl(dsim->regs + DSIM_RXFIFO);
			buf[i] = val;
		}
		return len;
	case MIPI_DSI_RX_ACKNOWLEDGE_AND_ERROR_REPORT:
		dev_err(dsim->dev, "panel reports error %#lx\n",
			FIELD_GET(RXFIFO_LEN, val));
		return -EIO;
	default:
		dev_err(dsim->dev, "unexpected response %#x\n", val);
		return -EIO;
	}

	if (len > 0)
		buf[0] = FIELD_GET(RXFIFO_DATA0, val);
	if (len > 1)
		buf[1] = FIELD_GET(RXFIFO_DATA1, val);

	return len;
}

static ssize_t gs101_dsim_host_transfer(struct mipi_dsi_host *host,
					const struct mipi_dsi_msg *msg)
{
	struct gs101_dsim *dsim = host_to_dsim(host);
	struct mipi_dsi_packet packet;
	u32 header, done = INTSRC_PH_FIFO_EMPTY;
	ssize_t ret;

	ret = mipi_dsi_create_packet(&packet, msg);
	if (ret)
		return ret;

	if (packet.payload_length > DSIM_TX_FIFO_SIZE || msg->rx_len > DSIM_RX_FIFO_SIZE)
		return -EINVAL;

	guard(mutex)(&dsim->lock);

	if (!dsim->link_on)
		return -ESHUTDOWN;

	gs101_dsim_drain_rx(dsim);
	writel(INTSRC_CMD, dsim->regs + DSIM_INTSRC);

	if (packet.payload_length) {
		gs101_dsim_write_payload(dsim, packet.payload, packet.payload_length);
		done |= INTSRC_PL_FIFO_EMPTY;
	}

	header = packet.header[0] | packet.header[1] << 8 | packet.header[2] << 16;
	if (msg->rx_len) {
		writel(MIPI_DSI_SET_MAXIMUM_RETURN_PACKET_SIZE | msg->rx_len << 8,
		       dsim->regs + DSIM_PKTHDR);
		header |= PKTHDR_BTA;
	}
	writel(header, dsim->regs + DSIM_PKTHDR);

	ret = gs101_dsim_wait_int(dsim, done, DSIM_TX_TIMEOUT_US);
	if (!ret && msg->rx_len)
		ret = gs101_dsim_read_response(dsim, msg);
	if (ret < 0) {
		dev_err(dsim->dev, "command %#x failed: %zd, status %#x, fifo %#x\n",
			header, ret, readl(dsim->regs + DSIM_INTSRC),
			readl(dsim->regs + DSIM_FIFOCTRL));
		return ret;
	}

	return msg->rx_len ? ret : packet.size;
}

static void gs101_dsim_update(struct gs101_dsim *dsim, u32 reg, u32 clear, u32 set)
{
	writel((readl(dsim->regs + reg) & ~clear) | set, dsim->regs + reg);
}

static void gs101_dsim_sw_reset(struct gs101_dsim *dsim)
{
	u32 val;

	gs101_dsim_update(dsim, DSIM_SWRST, 0, SWRST_RESET);
	if (readl_poll_timeout(dsim->regs + DSIM_SWRST, val, !(val & SWRST_RESET),
			       10, DSIM_LINK_TIMEOUT_US))
		dev_err(dsim->dev, "software reset timed out\n");
}

/* How long the link may idle in a frame before it is an underrun, in 100 word clocks */
static u32 gs101_dsim_underrun(struct gs101_dsim *dsim,
			       const struct drm_display_mode *mode, u32 line_bytes)
{
	u64 word_clk = dsim->phy_cfg.hs_clk_rate / 16;
	/* the TE period may be 1 % short, and 1 ms of it is not usable */
	u64 frame_ns = div_u64(100ULL * NSEC_PER_SEC, drm_mode_vrefresh(mode) * 101) -
		       NSEC_PER_MSEC;
	/* 7 bytes of packet overhead per line, 2 bytes per word clock and lane */
	u64 active_ns = div64_u64((u64)mode->vdisplay * (line_bytes + 7) * NSEC_PER_SEC,
				  2 * dsim->phy_cfg.lanes * word_clk);

	if (frame_ns <= active_ns)
		return 0;

	return DIV_ROUND_UP(div_u64((frame_ns - active_ns) * word_clk, NSEC_PER_SEC), 100);
}

static void gs101_dsim_set_config(struct gs101_dsim *dsim,
				  const struct drm_display_mode *mode)
{
	const struct drm_dsc_config *dsc = dsim->device->dsc;
	u32 line_bytes = dsc->slice_chunk_size * dsc->slice_count;
	u32 pixels = line_bytes / 3;	/* the link counts 24 bit pixels */
	u32 te_clks = dsim->phy_cfg.hs_clk_rate / 16 / drm_mode_vrefresh(mode);

	gs101_dsim_update(dsim, DSIM_SFR_CTRL, 0, SFR_CTRL_SHADOW_REG_READ_EN);
	gs101_dsim_update(dsim, DSIM_CLK_CTRL, 0, CLK_CTRL_NONCONT_CLOCK_LANE);
	gs101_dsim_update(dsim, DSIM_DESKEW_CTRL, DESKEW_CTRL_HW_EN, 0);
	writel(FIELD_PREP(TIMEOUT_BTA, 0xff) | FIELD_PREP(TIMEOUT_LPRX, 0xffff),
	       dsim->regs + DSIM_TIMEOUT);
	writel(FIELD_PREP(ESCMODE_STOP_STATE_CNT, 10), dsim->regs + DSIM_ESCMODE);

	writel(gs101_dsim_underrun(dsim, mode, line_bytes), dsim->regs + DSIM_UNDERRUN_CTRL);
	writel(pixels, dsim->regs + DSIM_THRESHOLD);
	writel(FIELD_PREP(RESOL_VRESOL, mode->vdisplay) | FIELD_PREP(RESOL_HRESOL, pixels),
	       dsim->regs + DSIM_RESOL);
	writel(mode->vdisplay, dsim->regs + DSIM_NUM_OF_TRANSFER);
	writel(FIELD_PREP(CONFIG_PIXEL_FORMAT, CONFIG_PIXEL_FORMAT_RGB24) |
	       CONFIG_EOTP_EN | FIELD_PREP(CONFIG_NUM_OF_DATA_LANE, dsim->phy_cfg.lanes - 1) |
	       FIELD_PREP(CONFIG_LANES_EN, GENMASK(dsim->phy_cfg.lanes, 0)),
	       dsim->regs + DSIM_CONFIG);
	/* the compression bit is ignored while the shadow registers are off */
	gs101_dsim_update(dsim, DSIM_SFR_CTRL, 0, SFR_CTRL_SHADOW_EN);
	gs101_dsim_update(dsim, DSIM_CONFIG, 0, CONFIG_CPRS_EN);

	writel(CPRS_CTRL_MULTI_SLICE_PACKET |
	       FIELD_PREP(CPRS_CTRL_NUM_OF_SLICE, dsc->slice_count),
	       dsim->regs + DSIM_CPRS_CTRL);
	writel(FIELD_PREP(SLICE01_SLICE1, dsc->slice_width) |
	       FIELD_PREP(SLICE01_SLICE0, dsc->slice_width), dsim->regs + DSIM_SLICE01);

	/* TE is expected between 95 % and 110 % of the frame time */
	gs101_dsim_update(dsim, DSIM_CMD_CONFIG, CMD_CONFIG_PKT_GO_EN, 0);
	writel(mode->hdisplay * 2 / 100, dsim->regs + DSIM_CMD_TE_CTRL0);
	writel(FIELD_PREP(CMD_TE_CTRL1_PROTECT_ON, te_clks / 100 * 95 / 100) |
	       FIELD_PREP(CMD_TE_CTRL1_TOUT, te_clks / 100 * 110 / 100),
	       dsim->regs + DSIM_CMD_TE_CTRL1);
}

static int gs101_dsim_link_on(struct gs101_dsim *dsim, const struct drm_display_mode *mode)
{
	u32 lanes = GENMASK(dsim->phy_cfg.lanes, 0);
	int ret;

	/* the link runs from the oscillator until the PLL of the PHY is up */
	gs101_dsim_update(dsim, DSIM_CLK_CTRL, CLK_CTRL_CLOCK_SEL, 0);
	gs101_dsim_sw_reset(dsim);
	gs101_dsim_update(dsim, DSIM_CONFIG, 0, FIELD_PREP(CONFIG_LANES_EN, lanes));
	gs101_dsim_update(dsim, DSIM_CLK_CTRL,
			  CLK_CTRL_LANE_ESCCLK_EN | CLK_CTRL_ESC_PRESCALER,
			  FIELD_PREP(CLK_CTRL_LANE_ESCCLK_EN, lanes) |
			  FIELD_PREP(CLK_CTRL_ESC_PRESCALER, dsim->esc_div) |
			  CLK_CTRL_WORDCLK_EN | CLK_CTRL_ESCCLK_EN);

	ret = phy_power_on(dsim->phy);
	if (ret) {
		dev_err(dsim->dev, "failed to power on the PHY: %d\n", ret);
		return ret;
	}

	gs101_dsim_update(dsim, DSIM_CLK_CTRL, 0, CLK_CTRL_CLOCK_SEL);
	gs101_dsim_set_config(dsim, mode);
	gs101_dsim_update(dsim, DSIM_CLK_CTRL, 0, CLK_CTRL_TX_REQUEST_HSCLK);
	writel(~(u32)INTSRC_CMD, dsim->regs + DSIM_INTMSK);
	writel(~0, dsim->regs + DSIM_INTSRC);

	return 0;
}

static void gs101_dsim_link_off(struct gs101_dsim *dsim)
{
	u32 val;

	writel(~0, dsim->regs + DSIM_INTMSK);
	gs101_dsim_update(dsim, DSIM_CLK_CTRL, CLK_CTRL_TX_REQUEST_HSCLK, 0);
	if (readl_poll_timeout(dsim->regs + DSIM_DPHY_STATUS, val,
			       val & DPHY_STATUS_STOPSTATE_CLK, 10, DSIM_LINK_TIMEOUT_US))
		dev_err(dsim->dev, "clock lane does not stop\n");

	gs101_dsim_update(dsim, DSIM_CLK_CTRL, CLK_CTRL_CLOCK_SEL, 0);
	phy_power_off(dsim->phy);
	gs101_dsim_update(dsim, DSIM_CLK_CTRL,
			  CLK_CTRL_LANE_ESCCLK_EN | CLK_CTRL_ESCCLK_EN, 0);
	gs101_dsim_sw_reset(dsim);
}

/* Tell the PHY how the bootloader runs it, so that it can be turned off and on. */
static int gs101_dsim_init_phy(struct gs101_dsim *dsim)
{
	struct mipi_dsi_device *device = dsim->device;
	u32 word_mhz = device->hs_rate / 16 / HZ_PER_MHZ;
	int ret;

	if (!device->dsc || !device->hs_rate)
		return dev_err_probe(dsim->dev, -EINVAL,
				     "the panel needs DSC and a link rate\n");

	ret = phy_mipi_dphy_get_default_config_for_hsclk(device->hs_rate, device->lanes,
							 &dsim->phy_cfg);
	if (ret)
		return ret;

	dsim->esc_div = DIV_ROUND_UP(word_mhz, DSIM_MAX_ESC_CLK_MHZ);
	dsim->phy_cfg.lp_clk_rate = word_mhz / dsim->esc_div * HZ_PER_MHZ;

	ret = phy_configure(dsim->phy, (union phy_configure_opts *)&dsim->phy_cfg);
	if (ret)
		return dev_err_probe(dsim->dev, ret, "failed to configure the PHY\n");

	return phy_power_on(dsim->phy);
}

/* The settings of the encoder the bootloader set up, for the PPS of the panel. */
static int gs101_dsim_fill_dsc(struct drm_dsc_config *dsc)
{
	int ret;

	dsc->convert_rgb = true;
	dsc->simple_422 = false;
	dsc->vbr_enable = false;
	dsc->line_buf_depth = dsc->bits_per_component + 1;

	drm_dsc_set_const_params(dsc);
	drm_dsc_set_rc_buf_thresh(dsc);

	ret = drm_dsc_setup_rc_params(dsc, DRM_DSC_1_1_PRE_SCR);
	if (ret)
		return ret;

	dsc->initial_scale_value = drm_dsc_initial_scale_value(dsc);

	return drm_dsc_compute_rc_parameters(dsc);
}

/* The DECON has the DSC encoders; NULL as long as there is no panel */
const struct drm_dsc_config *gs101_dsim_get_dsc(struct drm_bridge *bridge)
{
	struct gs101_dsim *dsim = container_of(bridge, struct gs101_dsim, bridge);

	return dsim->device ? dsim->device->dsc : NULL;
}

static int gs101_dsim_host_attach(struct mipi_dsi_host *host,
				  struct mipi_dsi_device *device)
{
	struct gs101_dsim *dsim = host_to_dsim(host);
	struct drm_bridge *panel_bridge;
	int ret;

	if (device->dsc) {
		ret = gs101_dsim_fill_dsc(device->dsc);
		if (ret)
			return ret;
	}

	panel_bridge = of_drm_find_and_get_bridge(device->dev.of_node);
	if (!panel_bridge)
		return -EPROBE_DEFER;

	/* released together with this bridge */
	dsim->bridge.next_bridge = panel_bridge;
	dsim->device = device;

	if (dsim->phy) {
		ret = gs101_dsim_init_phy(dsim);
		if (ret) {
			drm_bridge_clear_and_put(&dsim->bridge.next_bridge);
			return ret;
		}
	}

	drm_bridge_add(&dsim->bridge);

	return 0;
}

static int gs101_dsim_host_detach(struct mipi_dsi_host *host,
				  struct mipi_dsi_device *device)
{
	struct gs101_dsim *dsim = host_to_dsim(host);

	drm_bridge_remove(&dsim->bridge);
	drm_bridge_clear_and_put(&dsim->bridge.next_bridge);

	return 0;
}

static const struct mipi_dsi_host_ops gs101_dsim_host_ops = {
	.attach = gs101_dsim_host_attach,
	.detach = gs101_dsim_host_detach,
	.transfer = gs101_dsim_host_transfer,
};

static int gs101_dsim_bridge_attach(struct drm_bridge *bridge,
				    struct drm_encoder *encoder,
				    enum drm_bridge_attach_flags flags)
{
	return drm_bridge_attach(encoder, bridge->next_bridge, bridge, flags);
}

static void gs101_dsim_atomic_pre_enable(struct drm_bridge *bridge,
					 struct drm_atomic_commit *state)
{
	struct gs101_dsim *dsim = container_of(bridge, struct gs101_dsim, bridge);
	struct drm_connector *connector;
	struct drm_crtc_state *crtc_state;
	struct drm_crtc *crtc;
	int ret;

	guard(mutex)(&dsim->lock);

	if (dsim->link_on)
		return;

	connector = drm_atomic_get_new_connector_for_encoder(state, bridge->encoder);
	crtc = drm_atomic_get_new_connector_state(state, connector)->crtc;
	crtc_state = drm_atomic_get_new_crtc_state(state, crtc);

	ret = pm_runtime_resume_and_get(dsim->dev);
	if (ret) {
		dev_err(dsim->dev, "failed to resume: %d\n", ret);
		return;
	}

	dsim->link_on = !gs101_dsim_link_on(dsim, &crtc_state->adjusted_mode);
	if (!dsim->link_on)
		pm_runtime_put(dsim->dev);
}

static void gs101_dsim_atomic_post_disable(struct drm_bridge *bridge,
					   struct drm_atomic_commit *state)
{
	struct gs101_dsim *dsim = container_of(bridge, struct gs101_dsim, bridge);

	guard(mutex)(&dsim->lock);

	/* without the PHY the link stays as the bootloader left it */
	if (!dsim->link_on || !dsim->phy)
		return;

	gs101_dsim_link_off(dsim);
	dsim->link_on = false;
	pm_runtime_put(dsim->dev);
}

static const struct drm_bridge_funcs gs101_dsim_bridge_funcs = {
	.atomic_duplicate_state = drm_atomic_helper_bridge_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_bridge_destroy_state,
	.atomic_create_state = drm_atomic_helper_bridge_create_state,
	.attach = gs101_dsim_bridge_attach,
	.atomic_pre_enable = gs101_dsim_atomic_pre_enable,
	.atomic_post_disable = gs101_dsim_atomic_post_disable,
};

static int gs101_dsim_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gs101_dsim *dsim;
	int ret;

	dsim = devm_drm_bridge_alloc(dev, struct gs101_dsim, bridge,
				     &gs101_dsim_bridge_funcs);
	if (IS_ERR(dsim))
		return PTR_ERR(dsim);

	dsim->dev = dev;

	ret = devm_mutex_init(dev, &dsim->lock);
	if (ret)
		return ret;

	dsim->regs = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(dsim->regs))
		return PTR_ERR(dsim->regs);

	dsim->phy = devm_phy_optional_get(dev, "dphy");
	if (IS_ERR(dsim->phy))
		return dev_err_probe(dev, PTR_ERR(dsim->phy), "failed to get the PHY\n");

	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return ret;

	/* the link is up since the bootloader */
	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return dev_err_probe(dev, ret, "failed to resume\n");

	if (!(readl(dsim->regs + DSIM_LINK_STATUS3) & LINK_STATUS3_PLL_STABLE) &&
	    !readl(dsim->regs + DSIM_FIFOCTRL)) {
		ret = dev_err_probe(dev, -ENODEV, "not set up by the bootloader\n");
		goto err_put;
	}
	dsim->link_on = true;

	platform_set_drvdata(pdev, dsim);

	dsim->bridge.of_node = dev->of_node;
	dsim->bridge.type = DRM_MODE_CONNECTOR_DSI;

	dsim->host.dev = dev;
	dsim->host.ops = &gs101_dsim_host_ops;

	ret = mipi_dsi_host_register(&dsim->host);
	if (ret)
		goto err_put;

	return 0;

err_put:
	pm_runtime_put_sync(dev);
	return ret;
}

static void gs101_dsim_remove(struct platform_device *pdev)
{
	struct gs101_dsim *dsim = platform_get_drvdata(pdev);

	mipi_dsi_host_unregister(&dsim->host);
	if (dsim->link_on)
		pm_runtime_put_sync(&pdev->dev);
}

static const struct dev_pm_ops gs101_dsim_pm_ops = {
	SYSTEM_SLEEP_PM_OPS(pm_runtime_force_suspend, pm_runtime_force_resume)
};

static const struct of_device_id gs101_dsim_of_match[] = {
	{ .compatible = "google,gs201-dsim" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs101_dsim_of_match);

struct platform_driver gs101_dsim_driver = {
	.probe = gs101_dsim_probe,
	.remove = gs101_dsim_remove,
	.driver = {
		.name = "gs101-dsim",
		.of_match_table = gs101_dsim_of_match,
		.pm = pm_ptr(&gs101_dsim_pm_ops),
	},
};
