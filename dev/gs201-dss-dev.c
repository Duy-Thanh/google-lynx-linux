// SPDX-License-Identifier: GPL-2.0-only
/*
 * DEV ONLY - NOT FOR UPSTREAM.
 *
 * Tell the Pixel bootloader (ABL) that the kernel panicked, so that it keeps
 * the previous kernel log in ramoops instead of replacing it with a
 * "dummy pram" buffer.
 *
 * Mirrors the downstream debug-snapshot (DSS) driver: on panic it writes
 * DSS_SIGN_PANIC to DSS header + DSS_OFFSET_EMERGENCY_REASON.
 * Values from downstream include/dt-bindings/soc/google/debug-snapshot-def.h
 * and drivers/soc/google/debug/debug-snapshot-local.h (gs201).
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/panic_notifier.h>
#include <linux/sizes.h>
#include <linux/string.h>

#define DSS_HEADER_ADDR			0xd8100000
#define DSS_MAP_SIZE			SZ_4K

#define DSS_OFFSET_SCRATCH		0x100
#define DSS_OFFSET_EMERGENCY_REASON	0x300
#define DSS_OFFSET_PANIC_STRING		0xc00

#define DSS_SIGN_SCRATCH		0xd
#define DSS_SIGN_PANIC			0xbaba

#define DSS_PANIC_STRING_LEN		256

static void __iomem *dss_header;

static int gs201_dss_panic(struct notifier_block *nb, unsigned long event,
			   void *data)
{
	char msg[DSS_PANIC_STRING_LEN] = "Kernel panic";

	if (!dss_header)
		return NOTIFY_DONE;

	if (data)
		strscpy(msg, data, sizeof(msg));
	memcpy_toio(dss_header + DSS_OFFSET_PANIC_STRING, msg, strlen(msg) + 1);
	writel(DSS_SIGN_PANIC, dss_header + DSS_OFFSET_EMERGENCY_REASON);

	return NOTIFY_DONE;
}

static struct notifier_block gs201_dss_panic_nb = {
	.notifier_call = gs201_dss_panic,
	.priority = INT_MAX,
};

static int __init gs201_dss_dev_init(void)
{
	if (!of_machine_is_compatible("google,gs201"))
		return 0;

	dss_header = ioremap(DSS_HEADER_ADDR, DSS_MAP_SIZE);
	if (!dss_header) {
		pr_err("gs201-dss-dev: cannot map DSS header\n");
		return -ENOMEM;
	}

	/* Same as downstream at probe: mark the kernel as running */
	writel(DSS_SIGN_SCRATCH, dss_header + DSS_OFFSET_SCRATCH);

	atomic_notifier_chain_register(&panic_notifier_list, &gs201_dss_panic_nb);
	pr_info("gs201-dss-dev: panic reason hook at %#x (dev only)\n",
		DSS_HEADER_ADDR + DSS_OFFSET_EMERGENCY_REASON);
	return 0;
}
early_initcall(gs201_dss_dev_init);