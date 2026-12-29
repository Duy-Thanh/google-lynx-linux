// SPDX-License-Identifier: GPL-2.0
/*
 * acpmlog [N]: print the last N entries of the log that the ACPM firmware keeps
 * in the APM SRAM, oldest first. Read only. Times are in ms (49.152 MHz ticks).
 */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#define SRAM	0x18500000UL
#define SIZE	0x48000
#define INIT	0xa000

static uint32_t copy[SIZE / 4];

int main(int argc, char **argv)
{
	unsigned int n = argc > 1 ? atoi(argv[1]) : 100, i;
	int fd = open("/dev/mem", O_RDONLY | O_SYNC);
	volatile uint32_t *m = mmap(0, SIZE, PROT_READ, MAP_SHARED, fd, SRAM);
	uint32_t *f = copy + INIT / 4, front, base, size, len;

	if (fd < 0 || m == MAP_FAILED)
		return perror("mem"), 1;
	for (i = 0; i < 40; i++)
		f[i] = m[INIT / 4 + i];
	/* struct acpm_framework: log_buf_front, log_data, entry size, length */
	base = f[15] & 0xffffff; size = f[16]; len = f[17];
	fprintf(stderr, "front@%x data %x size %u len %u\n", f[14], base, size, len);
	if (size != 16 || !len || len > 4096 || base + size * len > SIZE ||
	    (f[14] & 0xffffff) >= SIZE)
		return fprintf(stderr, "unexpected layout\n"), 1;
	front = m[(f[14] & 0xffffff) / 4];
	for (i = 0; i < len * 4; i++)
		copy[base / 4 + i] = m[base / 4 + i];
	/* the names are only a few bytes, read them word by word */
	if (n >= len)
		n = len - 1;
	for (i = 0; i < n; i++) {
		uint32_t *e = copy + base / 4 + 4 * ((front + len - n + i) % len);
		uint64_t t = ((uint64_t)e[1] << 24) | (e[0] & 0xffffff);
		uint32_t s = e[2] & 0xffffff, w, k;
		char str[25] = "";

		if (e[0] >> 27 & 1) {
			printf("raw %x %x %x\n", e[1], e[2], e[3]);
			continue;
		}
		for (k = 0; k < 24 && s + k < SIZE; k++) {
			w = m[(s + k) / 4];
			str[k] = w >> (8 * ((s + k) % 4));
			if (!str[k])
				break;
		}
		printf("%12.4f %-10s %x\n", t / 49152.0, str, e[3]);
	}
	return 0;
}
