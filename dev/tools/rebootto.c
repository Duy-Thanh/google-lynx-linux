/* rebootto: reboot with a reason string, e.g. "rebootto bootloader".
 * reboot(2) LINUX_REBOOT_CMD_RESTART2; the reason reaches the reboot-mode
 * driver (nvmem-reboot-mode on the MAX77759), which ABL reads.
 * Freestanding (no libc), aarch64 raw syscalls. DEV tool for lynx bring-up. */
static long sc(long n, long a, long b, long c, long d)
{
	register long x8 asm("x8") = n;
	register long x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c, x3 asm("x3") = d;
	asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}
#define SYS_write  64
#define SYS_sync   81
#define SYS_exit   93
#define SYS_reboot 142
#define LINUX_REBOOT_MAGIC1		0xfee1deadL
#define LINUX_REBOOT_MAGIC2		672274793L
#define LINUX_REBOOT_CMD_RESTART2	0xA1B2C3D4L

static void out(const char *s)
{
	long n = 0;
	while (s[n])
		n++;
	sc(SYS_write, 2, (long)s, n, 0);
}

void cmain(long *sp)
{
	long argc = sp[0];
	char **argv = (char **)(sp + 1);

	if (argc != 2) {
		out("usage: rebootto REASON (bootloader, recovery, ...)\n");
		sc(SYS_exit, 1, 0, 0, 0);
	}
	sc(SYS_sync, 0, 0, 0, 0);
	sc(SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
	   LINUX_REBOOT_CMD_RESTART2, (long)argv[1]);
	out("rebootto: reboot(2) failed\n");
	sc(SYS_exit, 1, 0, 0, 0);
}

__attribute__((naked)) void _start(void)
{
	asm volatile("mov x0, sp\n\tbl cmain\n");
}
