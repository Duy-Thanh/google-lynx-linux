// SPDX-License-Identifier: GPL-2.0-only
/* chipdump BAR0 (ADDR LEN)...: dump chip memory through the register window, raw to stdout */
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
int main(int c, char **v)
{
	int fd = open("/dev/mem", O_RDWR | O_SYNC);
	volatile uint32_t *b = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, strtoul(v[1], 0, 16));
	static uint32_t buf[1 << 18];
	if (b == MAP_FAILED)
		return 1;
	for (int i = 2; i + 1 < c; i += 2) {
		uint32_t a = strtoul(v[i], 0, 16), n = strtoul(v[i + 1], 0, 16);
		for (uint32_t k = 0; k < n; k += 4) {
			uint32_t x = a + k;
			if (!k || !(x & 0x7ffff)) {
				b[0x310c / 4] = 0x40000000 | ((x >> 19) & 0x3f);
				(void)b[0x310c / 4];
			}
			buf[k / 4] = b[(0x80000 + (x & 0x7ffff)) / 4];
		}
		write(1, buf, n);
	}
	return 0;
}
