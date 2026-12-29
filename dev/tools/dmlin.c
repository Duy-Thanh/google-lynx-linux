// SPDX-License-Identifier: GPL-2.0-only
/*
 * dmlin NAME DEV START LEN [ro]: map LEN sectors of block device DEV from sector
 * START on as /dev/mapper/NAME (dm-linear). dmlin NAME removes the mapping.
 * A tiny stand-in for dmsetup in the initramfs (static, nolibc).
 */
#include "nolibc.h"
#include <linux/dm-ioctl.h>
#include <linux/fs.h>

static struct {
	struct dm_ioctl io;
	struct dm_target_spec spec;
	char params[128];
} req;

static int dm_cmd(int fd, unsigned long cmd, const char *what, const char *name,
		  unsigned int flags)
{
	memset(&req.io, 0, sizeof(req.io));
	req.io.version[0] = 4;
	req.io.data_size = sizeof(req);
	req.io.data_start = sizeof(req.io);
	req.io.flags = flags;
	req.io.target_count = cmd == DM_TABLE_LOAD;
	snprintf(req.io.name, sizeof(req.io.name), "%s", name);
	if (ioctl(fd, cmd, &req)) {
		fprintf(stderr, "dmlin: %s %s: %s\n", what, name, strerror(errno));
		return -1;
	}
	return 0;
}

int main(int argc, char **argv)
{
	unsigned long long start, len, size;
	unsigned int flags = 0;
	struct stat st;
	char path[160];
	dev_t dev;
	int fd, bd;

	if (argc != 2 && argc != 5 && !(argc == 6 && !strcmp(argv[5], "ro"))) {
		fprintf(stderr, "usage: dmlin NAME [DEV START LEN [ro]]\n");
		return 2;
	}

	fd = open("/dev/mapper/control", O_RDWR);
	if (fd < 0) {
		perror("dmlin: /dev/mapper/control");
		return 1;
	}
	snprintf(path, sizeof(path), "/dev/mapper/%s", argv[1]);

	if (argc == 2) {
		if (dm_cmd(fd, DM_DEV_REMOVE, "remove", argv[1], 0))
			return 1;
		unlink(path);
		return 0;
	}

	start = strtoull(argv[3], NULL, 0);
	len = strtoull(argv[4], NULL, 0);
	if (argc == 6)
		flags = DM_READONLY_FLAG;

	bd = open(argv[2], O_RDONLY);
	if (bd < 0 || fstat(bd, &st) || !S_ISBLK(st.st_mode) || ioctl(bd, BLKGETSIZE64, &size)) {
		fprintf(stderr, "dmlin: %s: not a usable block device\n", argv[2]);
		return 1;
	}
	size /= 512;
	if (!len || start >= size || len > size - start) {
		fprintf(stderr, "dmlin: area is outside of %s (%llu sectors)\n", argv[2], size);
		return 1;
	}

	if (dm_cmd(fd, DM_DEV_CREATE, "create", argv[1], flags))
		return 1;
	dev = makedev((req.io.dev >> 8) & 0xfff, (req.io.dev & 0xff) | ((req.io.dev >> 12) & 0xfff00));

	memset(&req.spec, 0, sizeof(req.spec));
	req.spec.length = len;
	req.spec.next = sizeof(req.spec) + sizeof(req.params);
	strcpy(req.spec.target_type, "linear");
	snprintf(req.params, sizeof(req.params), "%u:%u %llu", major(st.st_rdev),
		 minor(st.st_rdev), start);

	/* a suspend request without the suspend flag resumes, i.e. activates the table */
	if (dm_cmd(fd, DM_TABLE_LOAD, "load", argv[1], flags) ||
	    dm_cmd(fd, DM_DEV_SUSPEND, "resume", argv[1], flags)) {
		dm_cmd(fd, DM_DEV_REMOVE, "remove", argv[1], 0);
		return 1;
	}

	unlink(path);
	if (mknod(path, S_IFBLK | 0600, dev)) {
		perror(path);
		return 1;
	}
	printf("%s %u:%u\n", path, major(dev), minor(dev));
	return 0;
}
