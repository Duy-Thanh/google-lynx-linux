// SPDX-License-Identifier: GPL-2.0-only
/*
 * DEV: block device pattern test (static, nolibc).
 * blkpat w|r DEV OFFSET_MIB LEN_MIB SEED: write or verify a pattern in which every
 * 64-bit word depends on its position and on SEED. O_DIRECT, 1 MiB requests.
 */
#include "nolibc.h"

#define CHUNK	(1 << 20)

static unsigned long long pat(unsigned long long pos, unsigned long long seed)
{
	unsigned long long x = pos + seed * 0x9e3779b97f4a7c15ULL;

	x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
	x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
	return x ^ (x >> 31);
}

int main(int argc, char **argv)
{
	unsigned long long *buf, pos, off, end, seed, bad = 0;
	int fd, i, wr;

	if (argc != 6 || (argv[1][0] != 'w' && argv[1][0] != 'r')) {
		printf("usage: blkpat w|r DEV OFFSET_MIB LEN_MIB SEED\n");
		return 2;
	}
	wr = argv[1][0] == 'w';
	/* writes only through the mapping, never to a disk or partition itself */
	if (wr && strcmp(argv[2], "/dev/mapper/lynxroot")) {
		printf("blkpat: refusing to write to %s\n", argv[2]);
		return 2;
	}
	off = strtoul(argv[3], NULL, 0) * CHUNK;
	end = off + strtoul(argv[4], NULL, 0) * CHUNK;
	seed = strtoul(argv[5], NULL, 0);

	fd = open(argv[2], (wr ? O_RDWR : O_RDONLY) | 0200000 /* O_DIRECT on arm64 */);
	buf = mmap(NULL, CHUNK, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (fd < 0 || buf == MAP_FAILED || lseek(fd, off, SEEK_SET) != (off_t)off) {
		printf("blkpat: setup failed, errno %d\n", errno);
		return 1;
	}
	for (pos = off; pos < end; pos += CHUNK) {
		if (wr)
			for (i = 0; i < CHUNK / 8; i++)
				buf[i] = pat(pos + i * 8, seed);
		if ((wr ? write(fd, buf, CHUNK) : read(fd, buf, CHUNK)) != CHUNK) {
			printf("blkpat: I/O error at %lld, errno %d\n", pos, errno);
			return 1;
		}
		if (!wr)
			for (i = 0; i < CHUNK / 8; i++)
				if (buf[i] != pat(pos + i * 8, seed) && !bad++)
					printf("first mismatch at %lld\n", pos + i * 8);
	}
	if (wr && fsync(fd)) {
		printf("blkpat: fsync failed, errno %d\n", errno);
		return 1;
	}
	printf("%s %lld MiB at %lld MiB: %lld bad words\n", wr ? "wrote" : "read",
	       (end - off) / CHUNK, off / CHUNK, bad);
	return bad != 0;
}
