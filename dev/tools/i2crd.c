/* i2crd: read bytes from an I2C device register via /dev/i2c-N (I2C_RDWR).
 * Usage: i2crd BUS ADDR REG [LEN]   (numbers in hex, LEN default 2, max 16)
 * Prints: i2c-BUS 0xADDR reg 0xREG: b0 b1 ...
 * Freestanding (no libc), aarch64 raw syscalls. DEV tool for lynx bring-up. */
typedef unsigned long u64;
typedef unsigned short u16;
typedef unsigned char u8;

static long sc(long n, long a, long b, long c)
{
	register long x8 asm("x8") = n;
	register long x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c;
	asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
#define SYS_ioctl  29
#define SYS_openat 56
#define SYS_write  64
#define SYS_exit   93
#define I2C_RDWR   0x0707
#define I2C_M_RD   0x0001

struct i2c_msg { u16 addr, flags, len; u8 *buf; };
struct i2c_rdwr { struct i2c_msg *msgs; unsigned int nmsgs; };

static void out(const char *s, long n) { sc(SYS_write, 1, (long)s, n); }
static void die(const char *s, long n) { out(s, n); sc(SYS_exit, 1, 0, 0); }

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

static int hex2(u64 v, char *p) { p[0] = "0123456789abcdef"[(v >> 4) & 0xf]; p[1] = "0123456789abcdef"[v & 0xf]; return 2; }

long cmain(long *sp)
{
	long argc = sp[0];
	char **argv = (char **)(sp + 1);
	char path[] = "/dev/i2c-\0\0\0";
	u8 reg, buf[16];
	struct i2c_msg m[2];
	struct i2c_rdwr x = { m, 2 };
	u64 bus, addr, len = 2;
	char line[80];
	int n = 0;
	long fd;

	if (argc < 4)
		die("usage: i2crd BUS ADDR REG [LEN]\n", 32);
	bus = parse(argv[1]); addr = parse(argv[2]); reg = (u8)parse(argv[3]);
	if (argc > 4) len = parse(argv[4]);
	if (len < 1 || len > 16)
		die("i2crd: LEN 1..16\n", 17);
	if (bus > 0xff)
		die("i2crd: bad bus\n", 15);
	if (bus >= 0x10) { path[9] = "0123456789abcdef"[bus >> 4]; path[10] = "0123456789abcdef"[bus & 0xf]; }
	else path[9] = "0123456789abcdef"[bus];

	fd = sc(SYS_openat, -100, (long)path, 2 /* O_RDWR */);
	if (fd < 0)
		die("i2crd: open failed\n", 19);
	m[0] = (struct i2c_msg){ (u16)addr, 0, 1, &reg };
	m[1] = (struct i2c_msg){ (u16)addr, I2C_M_RD, (u16)len, buf };
	if (sc(SYS_ioctl, fd, I2C_RDWR, (long)&x) < 0)
		die("i2crd: transfer failed (NACK/timeout)\n", 38);

	for (const char *p = path + 5; *p; p++) line[n++] = *p;
	line[n++] = ' '; line[n++] = '0'; line[n++] = 'x'; n += hex2(addr, line + n);
	for (const char *p = " reg 0x"; *p; p++) line[n++] = *p;
	n += hex2(reg, line + n); line[n++] = ':';
	for (u64 i = 0; i < len; i++) { line[n++] = ' '; n += hex2(buf[i], line + n); }
	line[n++] = '\n';
	out(line, n);
	sc(SYS_exit, 0, 0, 0);
	return 0;
}

__attribute__((naked)) void _start(void)
{
	asm volatile("mov x0, sp\n\tbl cmain\n");
}
