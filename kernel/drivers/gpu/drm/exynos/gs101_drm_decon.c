// SPDX-License-Identifier: GPL-2.0-only
/*
 * Google gs101/gs201 Display and Enhancement Controller (DECON)
 *
 * DECON blends the layers read by the DPPs, compresses the result (DSC) and
 * sends it to a DSIM.
 *
 * The bootloader leaves DECON0 running with its splash screen on a command mode
 * panel. This driver takes over the interrupts, the trigger, the update of the
 * shadow registers and, through the DPP, the buffer. The window, DSC, DSIM and
 * panel configuration stay as the bootloader set them, so there is a single
 * mode, and turning the CRTC off only stops sending new frames.
 */

#include <linux/clk.h>
#include <linux/component.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_graph.h>
#include <linux/platform_device.h>

#include <drm/drm_atomic_state_helper.h>
#include <drm/drm_bridge.h>
#include <drm/drm_bridge_connector.h>
#include <drm/drm_connector.h>
#include <drm/drm_drv.h>
#include <drm/drm_encoder.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_modeset_helper_vtables.h>
#include <drm/drm_print.h>
#include <drm/drm_probe_helper.h>
#include <drm/drm_vblank.h>

#include "exynos_drm_crtc.h"
#include "exynos_drm_drv.h"
#include "exynos_drm_fb.h"
#include "exynos_drm_plane.h"
#include "gs101_drm_decon.h"

#define GS101_DECON_MAX_DPPS	6

struct gs101_decon {
	struct device *dev;
	void __iomem *main;
	struct clk_bulk_data *clks;
	int num_clks;
	struct gs101_dpp *dpps[GS101_DECON_MAX_DPPS];
	unsigned int num_dpps;

	struct drm_device *drm;
	struct exynos_drm_crtc *crtc;
	struct exynos_drm_plane plane;
	struct exynos_drm_plane_config plane_config;
	/* sent once the update it belongs to is on its way to the panel */
	struct drm_pending_vblank_event *event;

	struct drm_encoder encoder;
	struct drm_bridge *bridge;

	/* output without a DSI host in the device tree */
	struct drm_connector connector;
	struct drm_display_mode mode;
};

static const u32 gs101_decon_formats[] = {
	DRM_FORMAT_XRGB8888,
};

static void gs101_decon_set_trigger(struct gs101_decon *decon, bool on)
{
	u32 val = readl(decon->main + DECON_TRIG_CON);

	val &= ~(TRIG_CON_HW_TRIG_MASK | TRIG_CON_HW_TRIG_EN);
	val |= on ? TRIG_CON_HW_TRIG_EN : TRIG_CON_HW_TRIG_MASK;
	writel(val, decon->main + DECON_TRIG_CON);
}

static void gs101_decon_update_plane(struct exynos_drm_crtc *crtc,
				     struct exynos_drm_plane *plane)
{
	struct exynos_drm_plane_state *state = to_exynos_plane_state(plane->base.state);
	struct gs101_decon *decon = crtc->ctx;
	struct drm_framebuffer *fb = state->base.fb;

	gs101_dpp_set_buffer(decon->dpps[0], exynos_drm_fb_dma_addr(fb, 0),
			     fb->pitches[0] / fb->format->cpp[0], fb->height,
			     state->src.x, state->src.y);
}

static int gs101_decon_wait_run(struct gs101_decon *decon, u32 run, u32 timeout_us)
{
	u32 val;

	return readl_poll_timeout_atomic(decon->main + DECON_GLOBAL_CON, val,
					 (val & GLOBAL_CON_RUN_STATUS) == run,
					 10, timeout_us);
}

/*
 * The DECON fetches the next frame ahead of its trigger. It has to be stopped as
 * long as the DSI link is down, or both wait for each other afterwards.
 */
static void gs101_decon_start(struct gs101_decon *decon)
{
	u32 val = readl(decon->main + DECON_GLOBAL_CON);

	writel(val | GLOBAL_CON_DECON_EN | GLOBAL_CON_DECON_EN_F,
	       decon->main + DECON_GLOBAL_CON);
	writel(SHD_REG_UP_REQ_GLOBAL | SHD_REG_UP_REQ_CMP | SHD_REG_UP_REQ_WINS,
	       decon->main + DECON_SHD_REG_UP_REQ);

	/* it runs without a trigger, up to the point where it has data to send */
	if (gs101_decon_wait_run(decon, GLOBAL_CON_RUN_STATUS, 2000))
		dev_err(decon->dev, "does not start\n");

	gs101_decon_set_trigger(decon, true);
}

/*
 * The DSI host stops taking commands at the first TE of the panel until it gets a
 * frame. So the DECON has to be ready before the panel is turned on.
 */
static void gs101_decon_atomic_enable(struct exynos_drm_crtc *crtc)
{
	struct gs101_decon *decon = crtc->ctx;

	/* the buffer of the last frame may be gone */
	gs101_decon_update_plane(crtc, &decon->plane);
	gs101_decon_start(decon);
}

static void gs101_decon_atomic_disable(struct exynos_drm_crtc *crtc)
{
	struct gs101_decon *decon = crtc->ctx;
	u32 val, con;

	/* stop at the end of the next frame, the panel still sends TE */
	con = readl(decon->main + DECON_GLOBAL_CON);
	writel(con & ~GLOBAL_CON_DECON_EN_F, decon->main + DECON_GLOBAL_CON);
	writel(SHD_REG_UP_REQ_GLOBAL, decon->main + DECON_SHD_REG_UP_REQ);

	if (readl_poll_timeout(decon->main + DECON_GLOBAL_CON, val,
			       !(val & GLOBAL_CON_RUN_STATUS), 100, 50000)) {
		dev_err(decon->dev, "does not stop, forcing it off\n");
		writel(con & ~(GLOBAL_CON_DECON_EN | GLOBAL_CON_DECON_EN_F),
		       decon->main + DECON_GLOBAL_CON);
		if (gs101_decon_wait_run(decon, 0, 2000))
			dev_err(decon->dev, "still running\n");
	}

	gs101_decon_set_trigger(decon, false);
}

static int gs101_decon_atomic_check(struct exynos_drm_crtc *crtc,
				    struct drm_crtc_state *state)
{
	/* the window is always on */
	if (state->active && !(state->plane_mask & drm_plane_mask(crtc->base.primary)))
		return -EINVAL;

	return 0;
}

static enum drm_mode_status gs101_decon_mode_valid(struct exynos_drm_crtc *crtc,
						   const struct drm_display_mode *mode)
{
	struct gs101_decon *decon = crtc->ctx;

	/* the window has the size the bootloader set, at the rate of the panel */
	if (mode->hdisplay != decon->mode.hdisplay ||
	    mode->vdisplay != decon->mode.vdisplay)
		return MODE_PANEL;

	return MODE_OK;
}

/*
 * The hardware takes over the new settings as a whole at the next frame start and
 * then clears the request.
 */
static void gs101_decon_atomic_flush(struct exynos_drm_crtc *crtc)
{
	struct gs101_decon *decon = crtc->ctx;
	struct drm_crtc_state *state = crtc->base.state;
	unsigned long flags;

	spin_lock_irqsave(&decon->drm->event_lock, flags);

	writel(SHD_REG_UP_REQ_GLOBAL | SHD_REG_UP_REQ_WINS,
	       decon->main + DECON_SHD_REG_UP_REQ);

	if (state->event) {
		drm_WARN_ON(decon->drm, drm_crtc_vblank_get(&crtc->base));
		drm_WARN_ON(decon->drm, decon->event);
		decon->event = state->event;
		state->event = NULL;
	}

	spin_unlock_irqrestore(&decon->drm->event_lock, flags);
}

static const struct exynos_drm_crtc_ops gs101_decon_crtc_ops = {
	.atomic_enable = gs101_decon_atomic_enable,
	.atomic_disable = gs101_decon_atomic_disable,
	.atomic_check = gs101_decon_atomic_check,
	.mode_valid = gs101_decon_mode_valid,
	.update_plane = gs101_decon_update_plane,
	.atomic_flush = gs101_decon_atomic_flush,
};

static irqreturn_t gs101_decon_frame_start_irq(int irq, void *data)
{
	struct gs101_decon *decon = data;
	struct drm_device *drm;
	unsigned long flags;

	if (!(readl(decon->main + DECON_INT_PEND) & INT_FRAME_START))
		return IRQ_NONE;

	writel(INT_FRAME_START, decon->main + DECON_INT_PEND);

	/* the DRM device is complete once vblank support is set up */
	drm = READ_ONCE(decon->drm);
	if (!drm || !drm_dev_has_vblank(drm))
		return IRQ_HANDLED;

	drm_crtc_handle_vblank(&decon->crtc->base);

	spin_lock_irqsave(&drm->event_lock, flags);
	if (decon->event && !readl(decon->main + DECON_SHD_REG_UP_REQ)) {
		drm_crtc_send_vblank_event(&decon->crtc->base, decon->event);
		drm_crtc_vblank_put(&decon->crtc->base);
		decon->event = NULL;
	}
	spin_unlock_irqrestore(&drm->event_lock, flags);

	return IRQ_HANDLED;
}

static irqreturn_t gs101_decon_frame_done_irq(int irq, void *data)
{
	struct gs101_decon *decon = data;

	if (!(readl(decon->main + DECON_INT_PEND) & INT_FRAME_DONE))
		return IRQ_NONE;

	writel(INT_FRAME_DONE, decon->main + DECON_INT_PEND);

	return IRQ_HANDLED;
}

static irqreturn_t gs101_decon_extra_irq(int irq, void *data)
{
	struct gs101_decon *decon = data;
	u32 extra;

	if (!(readl(decon->main + DECON_INT_PEND) & INT_EXTRA))
		return IRQ_NONE;

	extra = readl(decon->main + DECON_INT_PEND_EXTRA);
	writel(extra, decon->main + DECON_INT_PEND_EXTRA);
	writel(INT_EXTRA, decon->main + DECON_INT_PEND);

	if (extra & INT_EXTRA_RESOURCE_CONFLICT)
		dev_err_ratelimited(decon->dev, "resource conflict\n");
	if (extra & INT_EXTRA_TIME_OUT)
		dev_err_ratelimited(decon->dev, "frame timeout\n");

	return IRQ_HANDLED;
}

static void gs101_decon_irq_disable(struct gs101_decon *decon)
{
	writel(0, decon->main + DECON_INT_EN);
	writel(0, decon->main + DECON_INT_EN_EXTRA);
	writel(~0, decon->main + DECON_INT_PEND_EXTRA);
	writel(~0, decon->main + DECON_INT_PEND);
}

static void gs101_decon_irq_enable(struct gs101_decon *decon)
{
	writel(INT_EXTRA_RESOURCE_CONFLICT | INT_EXTRA_TIME_OUT,
	       decon->main + DECON_INT_EN_EXTRA);
	writel(INT_FRAME_DONE | INT_FRAME_START | INT_EXTRA | INT_EN,
	       decon->main + DECON_INT_EN);
}

static int gs101_decon_get_modes(struct drm_connector *connector)
{
	struct gs101_decon *decon = container_of(connector, struct gs101_decon, connector);

	return drm_connector_helper_get_modes_fixed(connector, &decon->mode);
}

static const struct drm_connector_helper_funcs gs101_decon_connector_helper_funcs = {
	.get_modes = gs101_decon_get_modes,
};

static const struct drm_connector_funcs gs101_decon_connector_funcs = {
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = drm_connector_cleanup,
	.atomic_create_state = drm_atomic_helper_connector_create_state,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static const struct drm_encoder_funcs gs101_decon_encoder_funcs = {
	.destroy = drm_encoder_cleanup,
};

/* Without a DSI host, use the link and the panel the way the bootloader left them. */
static int gs101_decon_create_connector(struct gs101_decon *decon)
{
	int ret;

	ret = drm_connector_init(decon->drm, &decon->connector,
				 &gs101_decon_connector_funcs, DRM_MODE_CONNECTOR_DSI);
	if (ret)
		return ret;

	drm_connector_helper_add(&decon->connector, &gs101_decon_connector_helper_funcs);
	decon->connector.status = connector_status_connected;

	return drm_connector_attach_encoder(&decon->connector, &decon->encoder);
}

static int gs101_decon_create_output(struct gs101_decon *decon)
{
	struct drm_connector *connector;
	unsigned int width, height;
	int ret;

	gs101_dpp_get_size(decon->dpps[0], &width, &height);
	if (!width || !height)
		return -ENODEV;

	decon->mode = (struct drm_display_mode) {
		DRM_MODE_INIT(60, width, height, 0, 0)
	};
	drm_mode_set_name(&decon->mode);

	ret = drm_encoder_init(decon->drm, &decon->encoder, &gs101_decon_encoder_funcs,
			       DRM_MODE_ENCODER_DSI, NULL);
	if (ret)
		return ret;

	ret = exynos_drm_set_possible_crtcs(&decon->encoder, EXYNOS_DISPLAY_TYPE_LCD);
	if (ret)
		return ret;

	if (!decon->bridge)
		return gs101_decon_create_connector(decon);

	ret = drm_bridge_attach(&decon->encoder, decon->bridge, NULL,
				DRM_BRIDGE_ATTACH_NO_CONNECTOR);
	if (ret)
		return ret;

	connector = drm_bridge_connector_init(decon->drm, &decon->encoder);
	if (IS_ERR(connector))
		return PTR_ERR(connector);

	return drm_connector_attach_encoder(connector, &decon->encoder);
}

static int gs101_decon_bind(struct device *dev, struct device *master, void *data)
{
	struct gs101_decon *decon = dev_get_drvdata(dev);
	struct drm_device *drm = data;
	int ret;

	/* buffers are read by the DPPs, there is no SysMMU support yet */
	if (drm_dev_dma_dev(drm) == drm->dev)
		drm_dev_set_dma_dev(drm, gs101_dpp_dma_dev(decon->dpps[0]));

	decon->plane_config = (struct exynos_drm_plane_config) {
		.type = DRM_PLANE_TYPE_PRIMARY,
		.pixel_formats = gs101_decon_formats,
		.num_pixel_formats = ARRAY_SIZE(gs101_decon_formats),
	};
	ret = exynos_plane_init(drm, &decon->plane, 0, &decon->plane_config);
	if (ret)
		return ret;

	decon->crtc = exynos_drm_crtc_create(drm, &decon->plane.base,
					     EXYNOS_DISPLAY_TYPE_LCD,
					     &gs101_decon_crtc_ops, decon);
	if (IS_ERR(decon->crtc))
		return PTR_ERR(decon->crtc);

	/* the interrupt handler uses the CRTC once this is set */
	smp_store_release(&decon->drm, drm);

	return gs101_decon_create_output(decon);
}

static void gs101_decon_unbind(struct device *dev, struct device *master, void *data)
{
	struct gs101_decon *decon = dev_get_drvdata(dev);

	gs101_decon_irq_disable(decon);
	WRITE_ONCE(decon->drm, NULL);
	synchronize_irq(platform_get_irq_byname(to_platform_device(dev), "frame-start"));
	gs101_decon_irq_enable(decon);
}

static const struct component_ops gs101_decon_component_ops = {
	.bind = gs101_decon_bind,
	.unbind = gs101_decon_unbind,
};

static int gs101_decon_request_irq(struct platform_device *pdev, const char *name,
				   irq_handler_t handler, struct gs101_decon *decon)
{
	struct device *dev = &pdev->dev;
	const char *devname;
	int irq, ret;

	irq = platform_get_irq_byname(pdev, name);
	if (irq < 0)
		return irq;

	devname = devm_kasprintf(dev, GFP_KERNEL, "%s:%s", dev_name(dev), name);
	if (!devname)
		return -ENOMEM;

	ret = devm_request_irq(dev, irq, handler, 0, devname, decon);
	if (ret)
		return dev_err_probe(dev, ret, "failed to request irq %s\n", name);

	return 0;
}

static int gs101_decon_get_dpps(struct gs101_decon *decon)
{
	struct device_node *np = decon->dev->of_node;
	int i, num;

	num = of_count_phandle_with_args(np, "google,dpps", NULL);
	if (num < 1 || num > GS101_DECON_MAX_DPPS)
		return dev_err_probe(decon->dev, -EINVAL, "bad google,dpps\n");

	for (i = 0; i < num; i++) {
		struct device_node *dpp_np __free(device_node) =
			of_parse_phandle(np, "google,dpps", i);

		decon->dpps[i] = gs101_dpp_get(decon->dev, dpp_np);
		if (IS_ERR(decon->dpps[i]))
			return dev_err_probe(decon->dev, PTR_ERR(decon->dpps[i]),
					     "DPP %d not ready\n", i);
	}

	decon->num_dpps = num;

	return 0;
}

static int gs101_decon_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gs101_decon *decon;
	u32 con;
	int ret;

	decon = devm_kzalloc(dev, sizeof(*decon), GFP_KERNEL);
	if (!decon)
		return -ENOMEM;

	decon->dev = dev;

	ret = gs101_decon_get_dpps(decon);
	if (ret)
		return ret;

	if (of_graph_is_present(dev->of_node)) {
		decon->bridge = devm_drm_of_get_bridge(dev, dev->of_node, 0, 0);
		if (IS_ERR(decon->bridge))
			return dev_err_probe(dev, PTR_ERR(decon->bridge),
					     "failed to get the DSI host\n");
	}

	decon->main = devm_platform_ioremap_resource_byname(pdev, "main");
	if (IS_ERR(decon->main))
		return PTR_ERR(decon->main);

	ret = devm_clk_bulk_get_all_enabled(dev, &decon->clks);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to enable clocks\n");
	decon->num_clks = ret;

	con = readl(decon->main + DECON_GLOBAL_CON);
	if (!(con & GLOBAL_CON_DECON_EN_F) || !(con & GLOBAL_CON_CMD_MODE))
		return dev_err_probe(dev, -ENODEV,
				     "not set up by the bootloader (%#x)\n", con);

	gs101_decon_irq_disable(decon);

	ret = gs101_decon_request_irq(pdev, "frame-start",
				      gs101_decon_frame_start_irq, decon);
	if (ret)
		return ret;

	ret = gs101_decon_request_irq(pdev, "frame-done",
				      gs101_decon_frame_done_irq, decon);
	if (ret)
		return ret;

	ret = gs101_decon_request_irq(pdev, "extra", gs101_decon_extra_irq, decon);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, decon);

	gs101_decon_irq_enable(decon);

	ret = component_add(dev, &gs101_decon_component_ops);
	if (ret)
		gs101_decon_irq_disable(decon);

	return ret;
}

static void gs101_decon_remove(struct platform_device *pdev)
{
	component_del(&pdev->dev, &gs101_decon_component_ops);
	gs101_decon_irq_disable(platform_get_drvdata(pdev));
}

static const struct of_device_id gs101_decon_of_match[] = {
	{ .compatible = "google,gs201-decon" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs101_decon_of_match);

struct platform_driver gs101_decon_driver = {
	.probe = gs101_decon_probe,
	.remove = gs101_decon_remove,
	.driver = {
		.name = "gs101-decon",
		.of_match_table = gs101_decon_of_match,
	},
};
