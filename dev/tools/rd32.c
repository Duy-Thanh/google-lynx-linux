/* rd32: read 32-bit MMIO words via /dev/mem. Usage: rd32 ADDR [ADDR...]
 * Freestanding (no libc), aarch64 raw syscalls. DEV tool for lynx bring-up. */
typedef unsigned long u64;
typedef unsigned int u32;

static long sc(long n, long a, long b, long c, long d, long e, long f)
{
	register long x8 asm("x8") = n;
	register long x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c;
	register long x3 asm("x3") = d, x4 asm("x4") = e, x5 asm("x5") = f;
	asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory");
	return x0;
}
#define SYS_openat 56
#define SYS_write  64
#define SYS_exit   93
#define SYS_mmap   222

static void out(const char *s, long n) { sc(SYS_write, 1, (long)s, n, 0, 0, 0); }

static void hex(u64 v, int digits, char *p)
{
	for (int i = digits - 1; i >= 0; i--, v >>= 4)
		p[i] = "0123456789abcdef"[v & 0xf];
}

static u64 parse(const char *s)
{
	u64 v = 0;
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
		s += 2;
	for (; *s; s++) {
		char c = *s;
		v <<= 4;
		if (c >= '0' && c <= '9') v |= c - '0';
		else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
		else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
	}
	return v;
}

long cmain(long *sp)
{
	long argc = sp[0];
	char **argv = (char **)(sp + 1);
		int wr = argc >= 4 && argv[1][0] == '-' && argv[1][1] == 'w';
	long fd = sc(SYS_openat, -100, (long)"/dev/mem",
		     wr ? 0x101002 /* O_RDWR|O_SYNC */ : 0x101000 /* O_RDONLY|O_SYNC */, 0, 0, 0);

	if (fd < 0) {
		out("rd32: open /dev/mem failed\n", 27);
		sc(SYS_exit, 1, 0, 0, 0, 0, 0);
	}
	if (wr) {
		/* rd32 -w ADDR VALUE : write one 32-bit word, then read it back */
		u64 a = parse(argv[2]), v = parse(argv[3]), pg = a & ~0xfffUL;
		long m = sc(SYS_mmap, 0, 0x1000, 3 /* RW */, 1 /* MAP_SHARED */, fd, pg);
		char line[] = "0x00000000 := 0x00000000\n";

		if (m < 0 && m > -4096) {
			out("rd32: mmap failed\n", 18);
			sc(SYS_exit, 1, 0, 0, 0, 0, 0);
		}
		*(volatile u32 *)(m + (a & 0xfff)) = (u32)v;
		hex(a, 8, line + 2);
		hex(*(volatile u32 *)(m + (a & 0xfff)), 8, line + 16);
		out(line, sizeof(line) - 1);
		sc(SYS_exit, 0, 0, 0, 0, 0, 0);
	}
	for (long i = 1; i < argc; i++) {
		u64 a = parse(argv[i]), pg = a & ~0xfffUL;
		long m = sc(SYS_mmap, 0, 0x1000, 1 /* PROT_READ */, 1 /* MAP_SHARED */, fd, pg);
		char line[] = "0x00000000 = 0x00000000\n";

		hex(a, 8, line + 2);
		if (m < 0 && m > -4096) {
			out("rd32: mmap failed\n", 18);
			continue;
		}
		hex(*(volatile u32 *)(m + (a & 0xfff)), 8, line + 15);
		out(line, sizeof(line) - 1);
	}
	sc(SYS_exit, 0, 0, 0, 0, 0, 0);
	return 0;
}

__attribute__((naked)) void _start(void)
{
	asm volatile("mov x0, sp\n\tbl cmain\n");
}
