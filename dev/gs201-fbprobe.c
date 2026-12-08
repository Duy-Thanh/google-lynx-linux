// SPDX-License-Identifier: GPL-2.0-only
/*
 * DEV ONLY - NOT FOR UPSTREAM.
 *
 * Find the framebuffer the Pixel bootloader (ABL) is scanning out and expose it
 * as a "simple-framebuffer" so fbcon/simpledrm show the kernel log on the panel.
 *
 * ABL programs DPP channel 0 (attr 0x50047, DMA regs at 0x1c0b0000, see stock
 * gs201 DTB drmdpp@1C0B0000). The framebuffer address is read back from the
 * DPP RDMA registers (downstream display/samsung/cal_9845/regs-dpp.h):
 *   RDMA_IN_CTRL_0   0x08  image format in bits [13:8]
 *   RDMA_SRC_SIZE    0x10  full frame height [31:16] / width [15:0] (pixels)
 *   RDMA_BASEADDR_Y8 0x40  base address
 *
 * Enable with kernel parameter "gs201_fbprobe". The region is reserved with
 * memblock from the early_param hook, before the page allocator can use it.
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <linux/platform_data/simplefb.h>
#include <linux/platform_device.h>
#include <asm/early_ioremap.h>
#include <linux/string.h>
#include <asm/setup.h>

#define GS201_DPP0_DMA_BASE	0x1c0b0000
#define RDMA_IN_CTRL_0		0x08
#define RDMA_SRC_SIZE		0x10
#define RDMA_BASEADDR_Y8	0x40

static phys_addr_t fb_base;
static u32 fb_width, fb_height, fb_fmt;

static const char *gs201_fb_format(u32 idma_fmt)
{
	switch (idma_fmt) {
	case 2: return "a8b8g8r8";	/* IDMA ABGR8888 */
	case 3: return "a8r8g8b8";	/* IDMA ARGB8888 */
	case 6: return "x8b8g8r8";	/* IDMA XBGR8888 */
	case 7: return "x8r8g8b8";	/* IDMA XRGB8888 */
	default: return "a8r8g8b8";	/* best guess */
	}
}

/* Paint rows [y0, y1) with an opaque colour (alpha 0xff in the top byte) */
static void gs201_fb_paint(u32 *fb, u32 stride_px, u32 y0, u32 y1, u32 argb)
{
	u32 x, y;

	for (y = y0; y < y1; y++)
		for (x = 0; x < stride_px; x++)
			fb[y * stride_px + x] = argb;
}

static int __init gs201_fbprobe_early(char *arg)
{
    /* Marker: reached early_param -> force WDT reset within ~1 s */
	{
		void __iomem *wdt;

		wdt = early_ioremap(0x10060000, SZ_4K);
		if (wdt) {
			writel(0x100, wdt + 0x4);	/* WTDAT */
			writel(0x100, wdt + 0x8);	/* WTCNT */
			early_iounmap(wdt, SZ_4K);
		}
		for (;;)
			cpu_relax();
	}
    
	void __iomem *dma;
	u32 size, ctrl;

	dma = early_ioremap(GS201_DPP0_DMA_BASE, SZ_4K);
	if (!dma)
		return 0;

	fb_base = readl(dma + RDMA_BASEADDR_Y8);
	size = readl(dma + RDMA_SRC_SIZE);
	ctrl = readl(dma + RDMA_IN_CTRL_0);
	fb_fmt = (ctrl >> 8) & 0x3f;

	/*
	 * fbcon/simpledrm write pixels with alpha = 0, which the DPU blends as
	 * fully transparent (black screen). Switch the DMA format to the
	 * X (ignore alpha) variant: ABGR8888 (2) -> XBGR8888 (6),
	 * ARGB8888 (3) -> XRGB8888 (7).
	 */
	if (fb_fmt == 2 || fb_fmt == 3) {
		fb_fmt += 4;
		ctrl = (ctrl & ~(0x3f << 8)) | (fb_fmt << 8);
		writel(ctrl, dma + RDMA_IN_CTRL_0);
	}
	early_iounmap(dma, SZ_4K);

	fb_width = size & 0xffff;
	fb_height = size >> 16;

	/* Sanity: DRAM starts at 0x80000000 on gs201; expect ~1080x2400 */
	if (fb_base < 0x80000000 || fb_width < 640 || fb_width > 4096 ||
	    fb_height < 640 || fb_height > 4096) {
		fb_base = 0;
		return 0;
	}

	memblock_reserve(fb_base, PAGE_ALIGN(fb_width * fb_height * 4));

	/* Marker 1 (red, rows 0-49): reached early_param. Uncached mapping. */
	{
		u32 *fb = (u32 __force *)early_ioremap(fb_base, fb_width * 50 * 4);

		if (fb) {
			gs201_fb_paint(fb, fb_width, 0, 50, 0xffff0000);
			early_iounmap((void __iomem __force *)fb, fb_width * 50 * 4);
		}
	}
	return 0;
}
early_param("gs201_fbprobe", gs201_fbprobe_early);

static int __init gs201_fbprobe_register(void)
{
	struct simplefb_platform_data pd = { 0 };
	struct resource res = { 0 };
	struct platform_device *pdev;

	if (!fb_base)
		return 0;

    /* Marker 2 (green, rows 100-399): reached device_initcall */
	{
		u32 *fb = memremap(fb_base, fb_width * fb_height * 4, MEMREMAP_WC);

		if (fb) {
			gs201_fb_paint(fb, fb_width, 100, 400, 0xff00ff00);
			memunmap(fb);
		}
	}

	/* This run: markers only, do not hand the buffer to simpledrm/fbcon */
	if (!strstr(boot_command_line, "gs201_fbprobe=fbcon"))
		return 0;

	pd.width = 1080;	/* visible size of the S6E3FC5 panel */
	pd.height = 2400;
	pd.stride = fb_width * 4;
	pd.format = gs201_fb_format(fb_fmt);

	res.start = fb_base;
	res.end = fb_base + fb_width * fb_height * 4 - 1;
	res.flags = IORESOURCE_MEM;

	pdev = platform_device_register_resndata(NULL, "simple-framebuffer", 0,
						 &res, 1, &pd, sizeof(pd));
	pr_info("gs201-fbprobe: fb %pa %ux%u fmt %u (%s): %s\n", &fb_base,
		fb_width, fb_height, fb_fmt, pd.format,
		IS_ERR(pdev) ? "register failed" : "registered");
	return 0;
}
device_initcall(gs201_fbprobe_register);