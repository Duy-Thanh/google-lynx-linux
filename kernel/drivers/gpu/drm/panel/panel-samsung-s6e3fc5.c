// SPDX-License-Identifier: GPL-2.0-only
/*
 * Samsung S6E3FC5 AMOLED panel (Google Pixel 7a)
 *
 * The panel is a command mode one and gets a compressed (DSC) stream. The
 * bootloader hands it over running; the driver initializes it again after it has
 * been turned off. The I/O supply is shared and stays on.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>
#include <linux/units.h>

#include <video/mipi_display.h>

#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_connector.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>

/* 2 to 600 nits; the panel uses values above for its high brightness mode */
#define S6E3FC5_MAX_BRIGHTNESS		2047
#define S6E3FC5_DEFAULT_BRIGHTNESS	600

#define S6E3FC5_FREQ_CTRL		0x60
#define S6E3FC5_GLOBAL_PARAM		0xb0
#define S6E3FC5_TE_CTRL			0xb9
#define S6E3FC5_MIC_CTRL		0xc2
#define S6E3FC5_DSC_CTRL		0x9d
#define S6E3FC5_LEVEL2_KEY		0xf0
#define S6E3FC5_UPDATE			0xf7

struct s6e3fc5 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct gpio_desc *reset;
	struct regulator *vci;
	struct drm_dsc_config dsc;
	struct drm_connector *connector;
	int vrefresh;		/* what the panel is set to */
	bool initialized;
};

static struct s6e3fc5 *to_s6e3fc5(struct drm_panel *panel)
{
	return container_of(panel, struct s6e3fc5, panel);
}

/* The refresh rate of the mode being set; prepare runs after the state swap */
static int s6e3fc5_mode_vrefresh(struct s6e3fc5 *ctx)
{
	struct drm_connector *connector = ctx->connector;

	if (!connector || !connector->state || !connector->state->crtc)
		return 60;

	return drm_mode_vrefresh(&connector->state->crtc->state->mode);
}

static void s6e3fc5_set_vrefresh(struct s6e3fc5 *ctx,
				 struct mipi_dsi_multi_context *dsi_ctx, int vrefresh)
{
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_LEVEL2_KEY, 0x5a, 0x5a);
	if (vrefresh == 90) {
		mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_FREQ_CTRL, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_TE_CTRL, 0x31);
		/* position of the TE pulse, from byte 0x10 of the register on */
		mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_GLOBAL_PARAM,
					     0x00, 0x10, S6E3FC5_TE_CTRL);
		mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_TE_CTRL,
					     0x00, 0x25, 0x00, 0x0c);
	} else {
		mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_FREQ_CTRL, 0x08, 0x00);
		mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_TE_CTRL, 0x30);
	}
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_UPDATE, 0x0f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, S6E3FC5_LEVEL2_KEY, 0xa5, 0xa5);

	if (!dsi_ctx->accum_err)
		ctx->vrefresh = vrefresh;
}

static int s6e3fc5_power_on(struct s6e3fc5 *ctx)
{
	int ret;

	gpiod_direction_output(ctx->reset, 1);

	ret = regulator_enable(ctx->vci);
	if (ret)
		return ret;

	usleep_range(5000, 6000);
	gpiod_set_value_cansleep(ctx->reset, 0);
	usleep_range(10000, 11000);

	return 0;
}

static void s6e3fc5_power_off(struct s6e3fc5 *ctx)
{
	ctx->initialized = false;
	gpiod_direction_output(ctx->reset, 1);
	regulator_disable(ctx->vci);
}

static int s6e3fc5_prepare(struct drm_panel *panel)
{
	struct s6e3fc5 *ctx = to_s6e3fc5(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };
	int vrefresh = s6e3fc5_mode_vrefresh(ctx);
	struct drm_dsc_picture_parameter_set pps;
	int ret;

	/* the first time the panel is still running from the bootloader */
	if (ctx->initialized) {
		if (ctx->vrefresh != vrefresh)
			s6e3fc5_set_vrefresh(ctx, &dsi_ctx, vrefresh);
		return dsi_ctx.accum_err;
	}

	ret = s6e3fc5_power_on(ctx);
	if (ret)
		return ret;

	mipi_dsi_dcs_exit_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);

	mipi_dsi_dcs_set_column_address_multi(&dsi_ctx, 0, ctx->dsc.pic_width - 1);
	mipi_dsi_dcs_set_page_address_multi(&dsi_ctx, 0, ctx->dsc.pic_height - 1);

	s6e3fc5_set_vrefresh(ctx, &dsi_ctx, vrefresh);

	drm_dsc_pps_payload_pack(&pps, &ctx->dsc);
	mipi_dsi_compression_mode_multi(&dsi_ctx, true);
	mipi_dsi_picture_parameter_set_multi(&dsi_ctx, &pps);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, S6E3FC5_MIC_CTRL, 0x14);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, S6E3FC5_DSC_CTRL, 0x01);

	/* brightness control on */
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_WRITE_CONTROL_DISPLAY, 0x20);

	/* the display controller sends frames from here on */
	mipi_dsi_dcs_set_tear_on_multi(&dsi_ctx, MIPI_DSI_DCS_TEAR_MODE_VBLANK);

	if (dsi_ctx.accum_err) {
		s6e3fc5_power_off(ctx);
		return dsi_ctx.accum_err;
	}

	ctx->initialized = true;

	return 0;
}

static int s6e3fc5_unprepare(struct drm_panel *panel)
{
	struct s6e3fc5 *ctx = to_s6e3fc5(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);

	s6e3fc5_power_off(ctx);

	return 0;
}

static int s6e3fc5_enable(struct drm_panel *panel)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = to_s6e3fc5(panel)->dsi };

	mipi_dsi_dcs_set_display_on_multi(&dsi_ctx);

	return dsi_ctx.accum_err;
}

static int s6e3fc5_disable(struct drm_panel *panel)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = to_s6e3fc5(panel)->dsi };

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);

	return dsi_ctx.accum_err;
}

#define S6E3FC5_MODE(_vrefresh, _type)						\
{										\
	.clock = (1080 + 32 + 12 + 26) * (2400 + 12 + 4 + 26) * (_vrefresh) / 1000,	\
	.hdisplay = 1080,							\
	.hsync_start = 1080 + 32,						\
	.hsync_end = 1080 + 32 + 12,						\
	.htotal = 1080 + 32 + 12 + 26,						\
	.vdisplay = 2400,							\
	.vsync_start = 2400 + 12,						\
	.vsync_end = 2400 + 12 + 4,						\
	.vtotal = 2400 + 12 + 4 + 26,						\
	.width_mm = 70,								\
	.height_mm = 149,							\
	.type = DRM_MODE_TYPE_DRIVER | (_type),					\
}

static const struct drm_display_mode s6e3fc5_modes[] = {
	S6E3FC5_MODE(60, DRM_MODE_TYPE_PREFERRED),
	S6E3FC5_MODE(90, 0),
};

static int s6e3fc5_get_modes(struct drm_panel *panel, struct drm_connector *connector)
{
	struct drm_display_mode *mode;
	int i;

	to_s6e3fc5(panel)->connector = connector;

	for (i = 0; i < ARRAY_SIZE(s6e3fc5_modes); i++) {
		mode = drm_mode_duplicate(connector->dev, &s6e3fc5_modes[i]);
		if (!mode)
			return i;

		drm_mode_set_name(mode);
		drm_mode_probed_add(connector, mode);
	}

	connector->display_info.width_mm = s6e3fc5_modes[0].width_mm;
	connector->display_info.height_mm = s6e3fc5_modes[0].height_mm;

	return i;
}

static const struct drm_panel_funcs s6e3fc5_panel_funcs = {
	.prepare = s6e3fc5_prepare,
	.enable = s6e3fc5_enable,
	.disable = s6e3fc5_disable,
	.unprepare = s6e3fc5_unprepare,
	.get_modes = s6e3fc5_get_modes,
};

static int s6e3fc5_bl_update_status(struct backlight_device *bl)
{
	return mipi_dsi_dcs_set_display_brightness_large(bl_get_data(bl),
							 backlight_get_brightness(bl));
}

static int s6e3fc5_bl_get_brightness(struct backlight_device *bl)
{
	u16 brightness;
	int ret;

	/* the panel may be in reset */
	if (backlight_is_blank(bl))
		return bl->props.brightness;

	ret = mipi_dsi_dcs_get_display_brightness_large(bl_get_data(bl), &brightness);

	return ret < 0 ? ret : brightness;
}

static const struct backlight_ops s6e3fc5_bl_ops = {
	.update_status = s6e3fc5_bl_update_status,
	.get_brightness = s6e3fc5_bl_get_brightness,
};

static int s6e3fc5_create_backlight(struct s6e3fc5 *ctx)
{
	struct device *dev = &ctx->dsi->dev;
	struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.max_brightness = S6E3FC5_MAX_BRIGHTNESS,
	};
	u16 brightness;

	/* keep the brightness of the bootloader */
	if (mipi_dsi_dcs_get_display_brightness_large(ctx->dsi, &brightness) < 0 ||
	    !brightness || brightness > S6E3FC5_MAX_BRIGHTNESS)
		brightness = S6E3FC5_DEFAULT_BRIGHTNESS;
	props.brightness = brightness;

	ctx->panel.backlight =
		devm_backlight_device_register(dev, dev_name(dev), dev, ctx->dsi,
					       &s6e3fc5_bl_ops, &props);

	return PTR_ERR_OR_ZERO(ctx->panel.backlight);
}

static void s6e3fc5_release_power(void *data)
{
	struct s6e3fc5 *ctx = data;

	if (ctx->initialized)
		s6e3fc5_power_off(ctx);
}

static int s6e3fc5_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct s6e3fc5 *ctx;
	u8 id[3];
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct s6e3fc5, panel, &s6e3fc5_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_CLOCK_NON_CONTINUOUS;
	dsi->hs_rate = 1102 * HZ_PER_MHZ;

	/* the DSI host fills in the rest */
	ctx->dsc = (struct drm_dsc_config) {
		.dsc_version_major = 1,
		.dsc_version_minor = 1,
		.pic_width = s6e3fc5_modes[0].hdisplay,
		.pic_height = s6e3fc5_modes[0].vdisplay,
		.slice_width = 540,
		.slice_height = 48,
		.slice_count = 2,
		.bits_per_component = 8,
		.bits_per_pixel = 8 << 4,
		.block_pred_enable = true,
	};
	dsi->dsc = &ctx->dsc;

	ret = devm_regulator_get_enable(dev, "vddi");
	if (ret)
		return dev_err_probe(dev, ret, "failed to enable vddi\n");

	ctx->vci = devm_regulator_get(dev, "vci");
	if (IS_ERR(ctx->vci))
		return dev_err_probe(dev, PTR_ERR(ctx->vci), "failed to get vci\n");

	/* The bootloader has the panel running: leave the reset line as it is. */
	ctx->reset = devm_gpiod_get_optional(dev, "reset", GPIOD_ASIS);
	if (IS_ERR(ctx->reset))
		return dev_err_probe(dev, PTR_ERR(ctx->reset),
				     "failed to get the reset GPIO\n");

	ret = regulator_enable(ctx->vci);
	if (ret)
		return dev_err_probe(dev, ret, "failed to enable vci\n");
	ctx->initialized = true;
	ctx->vrefresh = 60;

	ret = devm_add_action_or_reset(dev, s6e3fc5_release_power, ctx);
	if (ret)
		return ret;

	ret = mipi_dsi_dcs_read(dsi, MIPI_DCS_GET_DISPLAY_ID, id, sizeof(id));
	if (ret != sizeof(id))
		return dev_err_probe(dev, ret < 0 ? ret : -EIO,
				     "failed to read the panel ID\n");
	dev_info(dev, "panel ID %*ph\n", (int)sizeof(id), id);

	ctx->panel.prepare_prev_first = true;

	ret = s6e3fc5_create_backlight(ctx);
	if (ret)
		return dev_err_probe(dev, ret, "failed to create the backlight\n");

	ret = devm_drm_panel_add(dev, &ctx->panel);
	if (ret)
		return ret;

	ret = devm_mipi_dsi_attach(dev, dsi);
	if (ret)
		return dev_err_probe(dev, ret, "failed to attach to the DSI host\n");

	return 0;
}

static const struct of_device_id s6e3fc5_of_match[] = {
	{ .compatible = "samsung,s6e3fc5" },
	{ }
};
MODULE_DEVICE_TABLE(of, s6e3fc5_of_match);

static struct mipi_dsi_driver s6e3fc5_driver = {
	.probe = s6e3fc5_probe,
	.driver = {
		.name = "panel-samsung-s6e3fc5",
		.of_match_table = s6e3fc5_of_match,
	},
};
module_mipi_dsi_driver(s6e3fc5_driver);

MODULE_AUTHOR("Nekkochan <nekkochan0x0007@proton.me>");
MODULE_DESCRIPTION("Samsung S6E3FC5 AMOLED panel driver");
MODULE_LICENSE("GPL");
