// SPDX-License-Identifier: GPL-2.0-only
/*
 * DEV ONLY - NOT FOR UPSTREAM.
 *
 * gs201 bring-up helpers until real drivers exist:
 *  - On panic, write DSS_SIGN_PANIC to the debug-snapshot (DSS) header so the
 *    Pixel bootloader (ABL) may keep ramoops, then force an immediate
 *    watchdog reset (PSCI SYSTEM_RESET/OFF appear not to work here).
 *  - head.S re-arms the APC watchdogs with a ~80 s timeout, so a hung kernel
 *    still gets a warm reset with RAM (ramoops) preserved.
 *
 * Values from downstream include/dt-bindings/soc/google/debug-snapshot-def.h,
 * drivers/soc/google/debug/debug-snapshot-local.h and gs201.dtsi.
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/panic_notifier.h>
#include <linux/sizes.h>
#include <linux/string.h>
#include <linux/delay.h>

#define DSS_HEADER_ADDR			0xd8100000
#define DSS_OFFSET_SCRATCH		0x100
#define DSS_OFFSET_EMERGENCY_REASON	0x300
#define DSS_OFFSET_PANIC_STRING		0xc00
#define DSS_SIGN_SCRATCH		0xd
#define DSS_SIGN_PANIC			0xbaba
#define DSS_PANIC_STRING_LEN		256

#define GS201_WDT_CL0_BASE		0x10060000
#define GS201_WDT_CL1_BASE		0x10070000
#define S3C2410_WTCNT			0x08

static void __iomem *dss_header;
static void __iomem *wdt[2];

static int gs201_dss_panic(struct notifier_block *nb, unsigned long event,
			   void *data)
{
	char msg[DSS_PANIC_STRING_LEN] = "Kernel panic";
	int i;

	if (dss_header) {
		if (data)
			strscpy(msg, data, sizeof(msg));
		memcpy_toio(dss_header + DSS_OFFSET_PANIC_STRING, msg, strlen(msg) + 1);
		writel(DSS_SIGN_PANIC, dss_header + DSS_OFFSET_EMERGENCY_REASON);
	}

	/* Let printk flush to ramoops, then fire the (armed) watchdogs now */
	mdelay(500);
	for (i = 0; i < ARRAY_SIZE(wdt); i++)
		if (wdt[i])
			writel(1, wdt[i] + S3C2410_WTCNT);

	return NOTIFY_DONE;
}

static struct notifier_block gs201_dss_panic_nb = {
	.notifier_call = gs201_dss_panic,
	.priority = INT_MIN,	/* run last, after other panic notifiers */
};

static int __init gs201_dss_dev_init(void)
{
	if (!of_machine_is_compatible("google,gs201"))
		return 0;

	dss_header = ioremap(DSS_HEADER_ADDR, SZ_4K);
	if (dss_header)
		writel(DSS_SIGN_SCRATCH, dss_header + DSS_OFFSET_SCRATCH);

	wdt[0] = ioremap(GS201_WDT_CL0_BASE, SZ_4K);
	wdt[1] = ioremap(GS201_WDT_CL1_BASE, SZ_4K);

	atomic_notifier_chain_register(&panic_notifier_list, &gs201_dss_panic_nb);
	pr_info("gs201-dss-dev: panic hook ready (DSS %s, wdt %s/%s)\n",
		dss_header ? "ok" : "fail", wdt[0] ? "ok" : "fail",
		wdt[1] ? "ok" : "fail");
	return 0;
}
early_initcall(gs201_dss_dev_init);